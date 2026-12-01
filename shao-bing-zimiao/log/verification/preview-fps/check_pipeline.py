#!/usr/bin/env python3
"""No-camera check for same-frame asynchronous JPEG, timing, debug restart and shutdown."""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time

out = Path(__file__).resolve().parent
root = out.parents[2]
os.environ.update(ROS_DOMAIN_ID='198', ROS_LOCALHOST_ONLY='1', ROS_LOG_DIR=str(out/'ros'))
import cv2
import numpy as np
import rclpy
from rcl_interfaces.msg import Parameter, ParameterValue
from rcl_interfaces.srv import GetParameters, SetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import Armors, DebugArmors, PipelineTiming
from sensor_msgs.msg import CompressedImage, Image

result = {'passed': False, 'camera': False, 'virtual_serial': True, 'domain': 198}
launch_log = (out/'startup.log').open('w')
diag_log = (out/'counter-smoke.log').open('w')
launch = subprocess.Popen(
    ['ros2', 'launch', 'rm_bringup', 'auto_aim.launch.py', 'camera:=false', 'virtual_serial:=true'],
    stdout=launch_log, stderr=subprocess.STDOUT, start_new_session=True)
node = None
counter = None
front, previews, timing = {}, {}, {}
armors = {}
def stamp(msg):
    return (msg.header.stamp.sec, msg.header.stamp.nanosec)
def stop(process):
    if process is not None and process.poll() is None:
        os.killpg(process.pid, signal.SIGINT)
        try:
            process.wait(timeout=6)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGTERM)
            process.wait(timeout=3)
try:
    rclpy.init()
    node = rclpy.create_node('async_preview_smoke')
    client = node.create_client(GetParameters, '/armor_detector/get_parameters')
    assert client.wait_for_service(timeout_sec=10), 'detector did not start'
    expected = {'selection.max_targets': 3, 'timing.enabled': True, 'timing.interval': 2.0,
                'selection.recovery_timeout': 0.2, 'classifier_deskew': True,
                'digit.max_number_aspect_ratio': 1.88, 'preview.width': 1280, 'preview.height': 720, 'preview.max_fps': 0.0}
    future = client.call_async(GetParameters.Request(names=list(expected)))
    rclpy.spin_until_future_complete(node, future, timeout_sec=3)
    response = future.result()
    assert response is not None and len(response.values) == len(expected)
    actual = {}
    for (key, wanted), value in zip(expected.items(), response.values):
        kind = 1 if isinstance(wanted, bool) else 2 if isinstance(wanted, int) else 3
        assert value.type == kind, (key, value.type)
        got = value.bool_value if kind == 1 else value.integer_value if kind == 2 else value.double_value
        assert abs(got-wanted) < 1e-9, (key, got, wanted)
        actual[key] = got
    result['parameters'] = actual
    subscriptions = [
        node.create_subscription(DebugArmors, '/armor_detector/debug_armors',
                                 lambda msg: front.__setitem__(stamp(msg), msg), qos_profile_sensor_data),
        node.create_subscription(Armors, '/armor_detector/armors',
                                 lambda msg: armors.__setitem__(stamp(msg), msg), qos_profile_sensor_data),
        node.create_subscription(CompressedImage, '/armor_detector/result_img/compressed',
                                 lambda msg: previews.__setitem__(stamp(msg), msg), qos_profile_sensor_data),
    ]
    for topic in ('/armor_detector/timing', '/armor_detector/preview_timing'):
        subscriptions.append(node.create_subscription(
            PipelineTiming, topic, lambda msg, topic=topic: timing.__setitem__(topic, msg),
            qos_profile_sensor_data))
    publisher = node.create_publisher(Image, '/image_raw', qos_profile_sensor_data)
    mode_client = node.create_client(SetParameters, '/armor_detector/set_parameters')
    assert mode_client.wait_for_service(timeout_sec=3)
    counter = subprocess.Popen(
        [sys.executable, str(root/'scripts/diagnose_detection.py'), '--seconds', '6.5',
         '--counters-only', '--output', str(out/'counter-smoke')],
        stdout=diag_log, stderr=subprocess.STDOUT, start_new_session=True)
    image = Image(height=1080, width=1440, encoding='rgb8', step=1440*3)
    image.header.frame_id = 'camera_optical_frame'
    image.data = bytes(1080*1440*3)
    start = time.monotonic()
    last_publish = 0
    pending = None
    disabled = enabled_again = False
    reenabled_stamp = None
    while time.monotonic()-start < 7:
        now = time.monotonic()
        elapsed = now-start
        if now-last_publish >= 0.05:
            image.header.stamp = node.get_clock().now().to_msg()
            publisher.publish(image)
            last_publish = now
        if pending is None and not disabled and elapsed > 2.5:
            request = SetParameters.Request(parameters=[Parameter(
                name='debug', value=ParameterValue(type=1, bool_value=False))])
            pending = mode_client.call_async(request)
        elif pending is not None and pending.done():
            assert all(row.successful for row in pending.result().results), pending.result()
            if not disabled:
                disabled = True
                pending = None
            else:
                enabled_again = True
                reenabled_stamp = stamp(image)
                pending = None
        elif pending is None and disabled and not enabled_again and elapsed > 3.0:
            request = SetParameters.Request(parameters=[Parameter(
                name='debug', value=ParameterValue(type=1, bool_value=True))])
            pending = mode_client.call_async(request)
        rclpy.spin_once(node, timeout_sec=0.01)
    assert disabled and enabled_again, 'debug restart failed'
    counter.wait(timeout=5)
    assert counter.returncode == 0, counter.returncode
    paired = set(front) & set(previews) & set(armors)
    assert paired, (len(front), len(previews), len(armors))
    assert any(key > reenabled_stamp for key in previews), 'preview did not recover after debug restart'
    for key in paired:
        assert front[key].selected_candidates == 0 and len(armors[key].armors) == 0
        assert previews[key].header.frame_id == 'camera_optical_frame'
    decoded = cv2.imdecode(np.frombuffer(previews[max(previews)].data, dtype=np.uint8), cv2.IMREAD_COLOR)
    assert decoded.shape[:2] == (720, 1280), decoded.shape
    for topic in ('/armor_detector/timing', '/armor_detector/preview_timing'):
        msg = timing[topic]
        assert msg.sample_count > 0 and len(msg.labels) == len(msg.mean_ms) == len(msg.p95_ms) == len(msg.max_ms)
        assert all(np.isfinite(value) and value >= 0 for row in (msg.mean_ms, msg.p95_ms, msg.max_ms) for value in row)
    report = json.loads((out/'counter-smoke/summary.json').read_text())
    assert '/armor_detector/timing' in report['pipeline_timings']
    assert '/armor_detector/preview_timing' in report['pipeline_timings']
    assert report['timing_missing_topics'] == ['/camera_driver/timing'], report['timing_missing_topics']
    assert not report['images'] and not report['tf']
    result.update(passed=True, detector_frames=len(front), armors_frames=len(armors),
                  jpeg_frames=len(previews), same_frame_pairs=len(paired),
                  debug_restart_passed=True, jpeg_shape=list(decoded.shape),
                  timings={topic: {'samples': msg.sample_count, 'labels': list(msg.labels),
                                   'mean_ms': list(msg.mean_ms), 'p95_ms': list(msg.p95_ms),
                                   'replaced_frames': msg.replaced_frames}
                           for topic, msg in timing.items()})
finally:
    stop(counter)
    if node is not None:
        node.destroy_node()
    if rclpy.ok():
        rclpy.shutdown()
    stop(launch)
    launch_log.close()
    diag_log.close()
    result['launch_returncode'] = launch.returncode
    (out/'startup-check.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n')
print(json.dumps(result, ensure_ascii=False))

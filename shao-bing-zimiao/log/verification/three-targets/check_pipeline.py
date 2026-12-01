#!/usr/bin/env python3
"""Bounded no-camera startup and actual diagnostic-message smoke check."""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time

out = Path(__file__).resolve().parent
root = out.parents[2]
os.environ.update(ROS_DOMAIN_ID='190', ROS_LOCALHOST_ONLY='1', ROS_LOG_DIR=str(out/'ros'))
import rclpy
from rcl_interfaces.srv import GetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import DebugArmors, TrackerDiagnostics
from sensor_msgs.msg import Image

result = {'passed': False, 'camera': False, 'virtual_serial': True, 'domain': 190}
launch_log = (out/'startup.log').open('w')
diag_log = (out/'counter-smoke.log').open('w')
launch = subprocess.Popen(
    ['ros2', 'launch', 'rm_bringup', 'auto_aim.launch.py', 'camera:=false', 'virtual_serial:=true'],
    stdout=launch_log, stderr=subprocess.STDOUT, start_new_session=True)
node = None
counter = None
front, back = {}, {}
def stamp(msg):
    return (msg.header.stamp.sec, msg.header.stamp.nanosec)
def stop(process):
    if process is not None and process.poll() is None:
        os.killpg(process.pid, signal.SIGINT)
        try:
            process.wait(timeout=5)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGTERM)
            process.wait(timeout=3)
try:
    rclpy.init()
    node = rclpy.create_node('three_targets_smoke')
    expected = {
        '/armor_detector': {'selection.max_targets': 3, 'selection.motion_enabled': True, 'selection.recovery_timeout': 0.2,
                            'selection.prediction_horizon': 0.1, 'tracking.enabled': False,
                            'classifier_deskew': True, 'digit.max_number_aspect_ratio': 1.88},
        '/armor_solver': {'tracker.max_prediction_gap': 0.25, 'tracker.lost_time_thres': 1.0},
    }
    result['parameters'] = {}
    for name, values in expected.items():
        client = node.create_client(GetParameters, name+'/get_parameters')
        assert client.wait_for_service(timeout_sec=10), name
        future = client.call_async(GetParameters.Request(names=list(values)))
        rclpy.spin_until_future_complete(node, future, timeout_sec=3)
        response = future.result()
        assert response is not None and len(response.values) == len(values), name
        actual = {}
        for (key, wanted), value in zip(values.items(), response.values):
            got = (value.bool_value if isinstance(wanted, bool) else
                   value.integer_value if isinstance(wanted, int) else value.double_value)
            assert value.type == (1 if isinstance(wanted, bool) else 2 if isinstance(wanted, int) else 3), key
            assert abs(got-wanted) < 1e-9, (key, got, wanted)
            actual[key] = got
        result['parameters'][name] = actual
    subscriptions = [
        node.create_subscription(DebugArmors, '/armor_detector/debug_armors',
                                 lambda msg: front.__setitem__(stamp(msg), msg), qos_profile_sensor_data),
        node.create_subscription(TrackerDiagnostics, '/armor_solver/debug_tracking',
                                 lambda msg: back.__setitem__(stamp(msg), msg), qos_profile_sensor_data),
    ]
    publisher = node.create_publisher(Image, '/image_raw', qos_profile_sensor_data)
    counter = subprocess.Popen(
        [sys.executable, str(root/'scripts/diagnose_detection.py'), '--seconds', '2',
         '--counters-only', '--output', str(out/'counter-smoke')],
        stdout=diag_log, stderr=subprocess.STDOUT, start_new_session=True)
    image = Image(height=1080, width=1440, encoding='rgb8', step=1440*3)
    image.header.frame_id = 'camera_optical_frame'
    image.data = bytes(1080*1440*3)
    deadline = time.monotonic()+3
    last_publish = 0
    while time.monotonic() < deadline:
        now = time.monotonic()
        if now-last_publish >= 0.10:
            image.header.stamp = node.get_clock().now().to_msg()
            publisher.publish(image)
            last_publish = now
        rclpy.spin_once(node, timeout_sec=0.02)
    counter.wait(timeout=5)
    assert counter.returncode == 0, counter.returncode
    paired = set(front) & set(back)
    assert paired, (len(front), len(back))
    for key in paired:
        assert front[key].selection_status == DebugArmors.SELECTION_NO_CANDIDATES
        assert front[key].selected_candidates == 0 and front[key].pose_outputs == 0
        assert back[key].reason == TrackerDiagnostics.NO_INPUT
        assert not back[key].measurement_matched and not back[key].resumed
    report = json.loads((out/'counter-smoke/summary.json').read_text())
    assert report['same_stamp_pipeline']['counts']['paired_frames'] > 0
    assert not report['diagnostic_warnings'], report['diagnostic_warnings']
    assert not report['images'] and not report['tf']
    result.update(passed=True, detector_frames=len(front), tracker_frames=len(back),
                  paired_frames=len(paired), counter_report_paired_frames=
                  report['same_stamp_pipeline']['counts']['paired_frames'])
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

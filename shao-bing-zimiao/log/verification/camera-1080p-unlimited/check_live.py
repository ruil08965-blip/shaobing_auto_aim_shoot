#!/usr/bin/env python3
"""Read actual ROI pixels/CameraInfo and bounded timing windows on the live graph."""
import json
import time
from pathlib import Path
from collections import Counter

import cv2
import numpy as np
import rclpy
from rcl_interfaces.srv import GetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import DebugArmors, PipelineTiming
from sensor_msgs.msg import CameraInfo, CompressedImage, Image

out = Path(__file__).resolve().parent
rclpy.init()
node = rclpy.create_node('check_hardware_camera_1080p')
timings = {}
infos = {}
raw = []
jpegs = []
selected = Counter()
pose_outputs = Counter()
subscriptions = []


def on_timing(topic, msg):
    timings.setdefault(topic, []).append({
        'fps': msg.sample_count / msg.window_seconds,
        'frames': msg.sample_count, 'window_s': msg.window_seconds,
        'mean_ms': dict(zip(msg.labels, msg.mean_ms)),
        'replaced': msg.replaced_frames})


def on_info(msg):
    infos[(msg.header.stamp.sec, msg.header.stamp.nanosec)] = msg
    while len(infos) > 100:
        del infos[next(iter(infos))]


def on_raw(msg):
    if not raw:
        raw.append(msg)


def on_jpeg(msg):
    jpegs.append(time.monotonic())
    if len(jpegs) == 1:
        decoded = cv2.imdecode(np.frombuffer(msg.data, np.uint8), cv2.IMREAD_COLOR)
        assert decoded.shape == (720, 1280, 3), decoded.shape
        cv2.imwrite(str(out / 'live_preview.jpg'), decoded)


def on_debug(msg):
    selected[msg.selected_candidates] += 1
    pose_outputs[msg.pose_outputs] += 1


report = {'passed': False}
try:
    for topic in ['/camera_driver/timing', '/armor_detector/timing', '/armor_detector/preview_timing']:
        subscriptions.append(node.create_subscription(
            PipelineTiming, topic, lambda msg, t=topic: on_timing(t, msg), qos_profile_sensor_data))
    subscriptions.append(node.create_subscription(CameraInfo, '/camera_info', on_info, qos_profile_sensor_data))
    raw_sub = node.create_subscription(Image, '/image_raw', on_raw, qos_profile_sensor_data)
    subscriptions.append(node.create_subscription(
        CompressedImage, '/armor_detector/result_img/compressed', on_jpeg, qos_profile_sensor_data))
    subscriptions.append(node.create_subscription(
        DebugArmors, '/armor_detector/debug_armors', on_debug, qos_profile_sensor_data))
    client = node.create_client(GetParameters, '/camera_driver/get_parameters')
    assert client.wait_for_service(timeout_sec=3)
    names = ['image_width', 'image_height', 'roi_offset_x', 'roi_offset_y', 'frame_rate',
             'frame_rate_limit_enabled', 'device_resulting_fps', 'exposure_time', 'gain']
    future = client.call_async(GetParameters.Request(names=names))
    rclpy.spin_until_future_complete(node, future, timeout_sec=3)
    assert future.result() is not None
    values = future.result().values
    params = {name: value.bool_value if value.type == 1 else value.integer_value
              if value.type == 2 else value.double_value for name, value in zip(names, values)}
    assert params['image_width'] == 1440 and params['image_height'] == 1080
    assert params['roi_offset_x'] == 0 and params['roi_offset_y'] == 0
    assert params['frame_rate'] == 0 and not params['frame_rate_limit_enabled']
    raw_deadline = time.monotonic() + 3
    while not raw and time.monotonic() < raw_deadline:
        rclpy.spin_once(node, timeout_sec=0.02)
    node.destroy_subscription(raw_sub)
    assert raw, 'No 1080p camera image arrived'
    image = raw[0]
    assert (image.width, image.height, image.encoding, image.step) == (1440, 1080, 'rgb8', 4320)
    assert len(image.data) == 1440 * 1080 * 3
    key = (image.header.stamp.sec, image.header.stamp.nanosec)
    pair_deadline = time.monotonic() + 1
    while key not in infos and time.monotonic() < pair_deadline:
        rclpy.spin_once(node, timeout_sec=0.01)
    assert key in infos, 'CameraInfo did not share the raw image stamp'
    info = infos[key]
    assert (info.width, info.height, info.header.frame_id) == (1440, 1080, image.header.frame_id)
    assert abs(info.k[0] - 2583.170104) < 1e-6
    assert abs(info.k[4] - 2580.434211) < 1e-6
    assert abs(info.k[2] - 691.974378) < 1e-6
    assert abs(info.k[5] - 534.778655) < 1e-6
    assert len(info.d) == 5 and abs(info.d[0] + 0.158571) < 1e-6
    pixels = np.frombuffer(image.data, np.uint8).reshape((1080, 1440, 3))
    cv2.imwrite(str(out / 'live_raw.jpg'), cv2.cvtColor(pixels, cv2.COLOR_RGB2BGR))
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        rclpy.spin_once(node, timeout_sec=0.02)
    assert len(jpegs) >= 2 and len(timings) == 3, (len(jpegs), list(timings))
    report.update(
        passed=True, parameters=params, image_size=[image.width, image.height],
        same_stamp_camera_info=True, published_k=list(info.k),
        published_p=list(info.p), published_d=list(info.d),
        raw_pixel_mean=float(pixels.mean()), raw_pixel_max=int(pixels.max()),
        timing_windows=timings, jpeg_received_fps=(len(jpegs)-1)/(jpegs[-1]-jpegs[0]),
        selected_candidates_per_frame=dict(selected), pose_outputs_per_frame=dict(pose_outputs),
        note='Native full-sensor capture, timing and JPEG output check; not a target recall or GUI refresh benchmark')
finally:
    node.destroy_node()
    rclpy.shutdown()
    (out / 'live-check.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
print(json.dumps({key: value for key, value in report.items() if key != 'timing_windows'}, ensure_ascii=False))

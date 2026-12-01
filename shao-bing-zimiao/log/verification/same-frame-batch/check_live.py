#!/usr/bin/env python3
"""Verify the preview cap and independently observe camera/detector output rates."""
import json
import time
from pathlib import Path

import cv2
import numpy as np
import rclpy
from rcl_interfaces.srv import GetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import PipelineTiming
from sensor_msgs.msg import CompressedImage

out = Path(__file__).resolve().parent
rclpy.init()
node = rclpy.create_node('check_same_frame_batch')
report = {'passed': False}
windows = {}
arrivals = []
subscriptions = []


def timing(msg, topic):
    windows.setdefault(topic, []).append({
        'fps': msg.sample_count / msg.window_seconds,
        'sample_count': msg.sample_count, 'window_seconds': msg.window_seconds,
        'mean_ms': dict(zip(msg.labels, msg.mean_ms))})


def preview(msg):
    arrivals.append(time.monotonic())
    if len(arrivals) == 1:
        pixels = cv2.imdecode(np.frombuffer(msg.data, np.uint8), cv2.IMREAD_COLOR)
        assert pixels.shape == (720, 1280, 3), pixels.shape


try:
    actual = {}
    for target, expected in [
        ('/armor_detector', {'preview.width': 1280, 'preview.height': 720, 'preview.max_fps': 75.0,
                           'classifier_batch_size': 3, 'classifier_threshold': 0.85,
                           'classifier_deskew': True, 'selection.max_targets': 3,
                           'digit.max_candidates': 64, 'tracking.enabled': False}),
        ('/camera_driver', {'image_width': 1440, 'image_height': 1080,
                            'frame_rate': 0.0, 'frame_rate_limit_enabled': False})]:
        client = node.create_client(GetParameters, target+'/get_parameters')
        assert client.wait_for_service(timeout_sec=5), target
        future = client.call_async(GetParameters.Request(names=list(expected)))
        rclpy.spin_until_future_complete(node, future, timeout_sec=3)
        assert future.result() is not None
        actual[target] = {}
        for (name, wanted), value in zip(expected.items(), future.result().values):
            kind = 1 if isinstance(wanted, bool) else 2 if isinstance(wanted, int) else 3
            assert value.type == kind, (name, value.type)
            got = value.bool_value if kind == 1 else value.integer_value if kind == 2 else value.double_value
            assert got == wanted, (name, got, wanted)
            actual[target][name] = got
    for topic in ['/camera_driver/timing', '/armor_detector/timing', '/armor_detector/preview_timing']:
        subscriptions.append(node.create_subscription(
            PipelineTiming, topic, lambda msg, t=topic: timing(msg, t), qos_profile_sensor_data))
    subscriptions.append(node.create_subscription(
        CompressedImage, '/armor_detector/result_img/compressed', preview, qos_profile_sensor_data))
    deadline = time.monotonic()+7
    while time.monotonic() < deadline:
        rclpy.spin_once(node, timeout_sec=0.02)
    assert len(windows) == 3 and len(arrivals) > 1
    assert all(w['fps'] <= 76 for w in windows['/armor_detector/preview_timing'])
    report.update(passed=True, parameters=actual, timing_windows=windows,
                  received_preview_fps=(len(arrivals)-1)/(arrivals[-1]-arrivals[0]),
                  preview_shape=[720,1280,3],
                  note='Current-scene output rates, not a guaranteed target recall or monitor refresh rate')
finally:
    node.destroy_node()
    rclpy.shutdown()
    (out/'live-check.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
print(json.dumps({'passed':report['passed'],'parameters':report.get('parameters'),
                  'received_preview_fps':report.get('received_preview_fps'),
                  'rates':{t:[round(w['fps'],1) for w in v] for t,v in windows.items()}}, ensure_ascii=False))

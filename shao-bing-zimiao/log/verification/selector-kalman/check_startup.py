#!/usr/bin/env python3
"""Check new detector startup parameters in an isolated ROS domain, no camera."""
import json
import os
from pathlib import Path
import signal
import subprocess
import time

import rclpy
from rcl_interfaces.srv import GetParameters

out = Path(__file__).resolve().parent
env = dict(os.environ, ROS_DOMAIN_ID='186', ROS_LOG_DIR=str(out/'ros'))
# These are also inherited by rclpy's context created below.
os.environ.update(ROS_DOMAIN_ID='186', ROS_LOG_DIR=str(out/'ros'))
expected = {
    'selection.motion_enabled': True,
    'selection.prediction_horizon': 0.10,
    'selection.max_prediction_scale': 2.0,
    'selection.measurement_noise_px': 2.0,
    'selection.acceleration_noise': 3000.0,
    'tracking.enabled': False,
    'classifier_deskew': True,
    'digit.max_number_aspect_ratio': 1.88,
    'preview.width': 1280,
    'preview.height': 720,
}
launch_log = (out/'startup.log').open('w')
process = subprocess.Popen(
    ['ros2', 'launch', 'rm_bringup', 'auto_aim.launch.py', 'camera:=false',
     'virtual_serial:=true'], env=env, stdout=launch_log,
    stderr=subprocess.STDOUT, start_new_session=True)
result = {'camera': False, 'virtual_serial': True, 'domain': 186, 'passed': False}
node = None
try:
    rclpy.init()
    node = rclpy.create_node('selector_kalman_startup_check')
    client = node.create_client(GetParameters, '/armor_detector/get_parameters')
    if not client.wait_for_service(timeout_sec=10):
        raise RuntimeError('detector parameter service did not start')
    request = GetParameters.Request(names=list(expected))
    future = client.call_async(request)
    rclpy.spin_until_future_complete(node, future, timeout_sec=3)
    response = future.result()
    if response is None or len(response.values) != len(expected):
        raise RuntimeError('incomplete detector parameter response')
    actual = {}
    for (name, wanted), value in zip(expected.items(), response.values):
        if isinstance(wanted, bool):
            got = value.bool_value
            assert value.type == 1, (name, value.type)
        elif isinstance(wanted, int):
            got = value.integer_value
            assert value.type == 2, (name, value.type)
        else:
            got = value.double_value
            assert value.type == 3, (name, value.type)
        assert abs(got-wanted) < 1e-9, (name, got, wanted)
        actual[name] = got
    result.update(parameters=actual, passed=True)
finally:
    if node is not None:
        node.destroy_node()
    if rclpy.ok():
        rclpy.shutdown()
    if process.poll() is None:
        os.killpg(process.pid, signal.SIGINT)
        try:
            process.wait(timeout=6)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGTERM)
            process.wait(timeout=3)
    launch_log.close()
    result['launch_returncode'] = process.returncode
    (out/'startup-check.json').write_text(json.dumps(result, ensure_ascii=False, indent=2)+'\n')
print(json.dumps(result, ensure_ascii=False))

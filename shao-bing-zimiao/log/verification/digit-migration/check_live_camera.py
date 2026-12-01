#!/usr/bin/env python3
"""One-time hardware regression for the already-running user's camera."""
import json
from pathlib import Path
import time

import rclpy
from rcl_interfaces.msg import Parameter, ParameterType, ParameterValue
from rcl_interfaces.srv import DescribeParameters, GetParameters, SetParameters
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import Image

rclpy.init()
node = rclpy.create_node('camera_float_parameter_regression')
state = {'images': 0}
subscription = node.create_subscription(
    Image, '/image_raw', lambda msg: state.update(
        images=state['images'] + 1, width=msg.width, height=msg.height), qos_profile_sensor_data)


def call(service, kind, request):
    client = node.create_client(kind, '/camera_driver/' + service)
    if not client.wait_for_service(timeout_sec=8):
        raise RuntimeError('Missing service: ' + service)
    future = client.call_async(request)
    end = time.monotonic() + 5
    while not future.done() and time.monotonic() < end:
        rclpy.spin_once(node, timeout_sec=0.05)
    if not future.done():
        raise RuntimeError('Service failed to reply: ' + service)
    response = future.result()
    node.destroy_client(client)
    return response


def set_value(name, value, integer=False):
    parameter_value = ParameterValue(type=ParameterType.PARAMETER_INTEGER if integer
                                     else ParameterType.PARAMETER_DOUBLE)
    if integer:
        parameter_value.integer_value = value
    else:
        parameter_value.double_value = value
    return call('set_parameters', SetParameters, SetParameters.Request(parameters=[
        Parameter(name=name, value=parameter_value)])).results[0]


try:
    request = DescribeParameters.Request(names=['exposure_time', 'gain'])
    descriptors = call('describe_parameters', DescribeParameters, request).descriptors
    assert all(d.type == ParameterType.PARAMETER_DOUBLE and d.floating_point_range
               and not d.integer_range for d in descriptors)
    assert set_value('exposure_time', 10000.0).successful
    assert not set_value('exposure_time', 10000, integer=True).successful
    assert not set_value('exposure_time', -1.0).successful
    values = call('get_parameters', GetParameters,
                  GetParameters.Request(names=['exposure_time'])).values
    assert values[0].double_value == 10000.0
    start_images = state['images']
    end = time.monotonic() + 2
    while time.monotonic() < end:
        rclpy.spin_once(node, timeout_sec=0.05)
    assert state['images'] > start_images + 5
    result = {'double_exposure_update_passed': True, 'integer_type_rejected': True,
              'invalid_range_rejected': True, 'float_range_descriptors_passed': True,
              'camera_keeps_publishing': True, 'exposure_time_us': values[0].double_value,
              'image_samples': state['images'], 'image_size_wh': [state['width'], state['height']]}
    output = Path('/home/z/桌面/shaobing/shao-bing-zimiao/log/live_digit_trial/camera-parameters.json')
    output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))
finally:
    node.destroy_node()
    rclpy.shutdown()

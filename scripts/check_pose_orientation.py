#!/usr/bin/env python3
"""Check the detector's pose labels using local test images and TF, without hardware."""

import json
import os
from pathlib import Path
import signal
import subprocess
import time

import cv2
import numpy as np
from cv_bridge import CvBridge
import rclpy
from rcl_interfaces.msg import Parameter, ParameterType, ParameterValue
from rcl_interfaces.srv import SetParameters
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import Armors
from rm_interfaces.srv import SetMode
from sensor_msgs.msg import CameraInfo, Image
from geometry_msgs.msg import TransformStamped
from tf2_ros import StaticTransformBroadcaster
from visualization_msgs.msg import MarkerArray
import yaml


def main():
    root = Path(__file__).resolve().parents[1]
    detector_config = yaml.safe_load((root / 'JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml').read_text())['/**']['ros__parameters']
    tracking_enabled = detector_config.get('tracking', {}).get('enabled', False)
    selection_enabled = detector_config.get('selection', {}).get('enabled', True)
    registration_enabled = detector_config.get('registration', {}).get('enabled', False)
    # A dedicated loopback-only DDS domain keeps the check separate from a running robot.
    os.environ['ROS_DOMAIN_ID'] = str(40 + os.getpid() % 120)
    os.environ['ROS_LOCALHOST_ONLY'] = '1'
    output = root / 'log' / 'pose_orientation_check'
    output.mkdir(parents=True, exist_ok=True)
    log = (output / 'detector.log').open('w')
    command = [
        'ros2', 'run', 'armor_detector', 'armor_detector_node', '--ros-args',
        '--params-file', str(root / 'JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml'),
        # Keep this legacy white pose fixture explicit; the deployed LED defaults
        # are covered by check_virtual_launch.py and the LED detector tests.
        '-p', 'digit.foreground_mode:=white',
        '-p', 'classifier_model:=package://armor_detector/model/lenet.onnx',
    ]
    if not registration_enabled:
        missing_template = output / 'intentionally-missing-template.png'
        if missing_template.exists():
            raise RuntimeError('Expected the disabled-template probe path to be absent')
        command += ['-p', 'registration.template_path:=' + str(missing_template)]
    process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT,
                               start_new_session=True)
    node = None
    summary = {'hardware_opened': False, 'armors': 0, 'result_images': 0,
               'result_sizes': [],
               'registration_enabled': registration_enabled,
               'tracking_enabled': tracking_enabled,
               'selection_enabled': selection_enabled,
               'disabled_template_path_probe': not registration_enabled,
               'pose_labels': [], 'debug_toggle_passed': False,
               'fixture_not_a_metric_accuracy_measurement': True,
               'latest_armors': 0, 'size_mismatch_rejected': False,
               'blank_frame_no_stale_pose': False,
               'mode_color_change_requires_confirmation': tracking_enabled or selection_enabled,
               'missing_exact_frame_responses': 0,
               'invalid_digit_parameter_rejected': False, 'geometry_is_read_only': False}
    try:
        rclpy.init()
        node = rclpy.create_node('pose_orientation_check')
        bridge = CvBridge()
        info_pub = node.create_publisher(CameraInfo, '/camera_info', qos_profile_sensor_data)
        image_pub = node.create_publisher(Image, '/image_raw', qos_profile_sensor_data)
        tf = StaticTransformBroadcaster(node)
        transform = TransformStamped()
        transform.header.frame_id = 'odom'
        transform.child_frame_id = 'camera_optical_frame'
        transform.transform.rotation.x = -0.5
        transform.transform.rotation.y = 0.5
        transform.transform.rotation.z = -0.5
        transform.transform.rotation.w = 0.5
        transform.header.stamp = node.get_clock().now().to_msg()
        tf.sendTransform(transform)
        config = yaml.safe_load((root / 'JF_vision/rm_bringup/config/camera_info.yaml').read_text())
        info = CameraInfo()
        info.width = config['image_width']
        info.height = config['image_height']
        info.distortion_model = config['distortion_model']
        info.k = config['camera_matrix']['data']
        info.d = config['distortion_coefficients']['data']
        info.header.frame_id = 'camera_optical_frame'
        digit = cv2.imread(str(root / 'JF_vision/rm_auto_aim/armor_detector/docs/digit_3.png'))
        image = None if digit is None else np.zeros((info.height, info.width, 3), np.uint8)
        if digit is not None:
            y, x = (info.height - digit.shape[0]) // 2, (info.width - digit.shape[1]) // 2
            image[y:y + digit.shape[0], x:x + digit.shape[1]] = digit
        if image is None:
            raise RuntimeError('Missing detector test image')
        image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
        labels = set()
        armors_by_stamp = {}
        last_snapshot_at = 0.0

        def stamp_key(stamp):
            return stamp.sec * 1000000000 + stamp.nanosec

        def on_armors(msg):
            if selection_enabled and len(msg.armors) > 1:
                raise RuntimeError('Single-target route published multiple current targets')
            summary['armors'] = max(summary['armors'], len(msg.armors))
            summary['latest_armors'] = len(msg.armors)
            armors_by_stamp[stamp_key(msg.header.stamp)] = len(msg.armors)

        def on_image(msg):
            nonlocal last_snapshot_at
            summary['result_images'] += 1
            dimensions = [msg.width, msg.height]
            if dimensions not in summary['result_sizes']:
                summary['result_sizes'].append(dimensions)
            now = time.monotonic()
            if now - last_snapshot_at < 0.5:
                return
            last_snapshot_at = now
            decoded = bridge.imgmsg_to_cv2(msg, desired_encoding='rgb8')
            if decoded.size:
                cv2.imwrite(str(output / 'result_latest.png'),
                            cv2.cvtColor(decoded, cv2.COLOR_RGB2BGR))

        def on_markers(msg):
            for marker in msg.markers:
                if 'deg q=' in marker.text:
                    labels.add(marker.text)

        subscriptions = [
            node.create_subscription(Armors, '/armor_detector/armors', on_armors, qos_profile_sensor_data),
            node.create_subscription(Image, '/armor_detector/result_img', on_image, 10),
            node.create_subscription(MarkerArray, '/armor_detector/marker', on_markers, 10),
        ]
        client = node.create_client(SetParameters, '/armor_detector/set_parameters')
        mode_client = node.create_client(SetMode, '/armor_detector/set_mode')
        start = time.monotonic()
        # First deliver an invalid calibration and verify that a valid one can recover the node.
        invalid_sent = False
        valid_after = None
        toggle_futures = []
        toggled_off_at = None
        while time.monotonic() - start < 25:
            if process.poll() is not None:
                raise RuntimeError('Detector exited; inspect ' + str(output / 'detector.log'))
            now = time.monotonic()
            if info_pub.get_subscription_count() > 0 and not invalid_sent:
                bad = CameraInfo()
                bad.header.frame_id = info.header.frame_id
                info_pub.publish(bad)
                invalid_sent = True
                valid_after = now + 0.5
            # CameraInfo uses best-effort QoS, so repeat the bad sample during discovery.
            if invalid_sent and valid_after is not None and now < valid_after:
                info_pub.publish(bad)
            if valid_after is not None and now >= valid_after:
                stamp = node.get_clock().now().to_msg()
                info.header.stamp = stamp
                info_pub.publish(info)
                frame = bridge.cv2_to_imgmsg(image, encoding='rgb8')
                frame.header = info.header
                image_pub.publish(frame)
            if labels and client.service_is_ready() and not toggle_futures:
                request = SetParameters.Request()
                request.parameters = [Parameter(name='debug', value=ParameterValue(
                    type=ParameterType.PARAMETER_BOOL, bool_value=False))]
                toggle_futures.append(client.call_async(request))
                toggled_off_at = now
            if len(toggle_futures) == 1 and toggle_futures[0].done() and now - toggled_off_at > 0.4:
                request = SetParameters.Request()
                request.parameters = [Parameter(name='debug', value=ParameterValue(
                    type=ParameterType.PARAMETER_BOOL, bool_value=True))]
                toggle_futures.append(client.call_async(request))
                summary['result_images'] = 0
            if (len(toggle_futures) == 2 and toggle_futures[-1].done()
                    and summary['result_images'] >= 2):
                summary['debug_toggle_passed'] = all(
                    future.result().results[0].successful for future in toggle_futures)
                break
            rclpy.spin_once(node, timeout_sec=0.08)
        summary['pose_labels'] = sorted(labels)
        if not (summary['armors'] > 0 and summary['pose_labels'] and summary['result_images'] > 0
                and summary['debug_toggle_passed']):
            raise RuntimeError('ROS pose check incomplete: ' + json.dumps(summary))
        if summary['result_sizes'] != [[1280, 720]]:
            raise RuntimeError('Detector preview is not 720p: ' + str(summary['result_sizes']))
        summary['native_input_size'] = [info.width, info.height]

        def set_one(name, kind, value):
            request = SetParameters.Request()
            parameter_value = ParameterValue(type=kind)
            if kind == ParameterType.PARAMETER_INTEGER:
                parameter_value.integer_value = value
            else:
                parameter_value.double_value = value
            request.parameters = [Parameter(name=name, value=parameter_value)]
            future = client.call_async(request)
            deadline = time.monotonic() + 4
            while not future.done() and time.monotonic() < deadline:
                rclpy.spin_once(node, timeout_sec=0.05)
            if not future.done():
                raise RuntimeError('Parameter request timed out: ' + name)
            return future.result().results[0].successful

        def set_mode(mode):
            if not mode_client.wait_for_service(timeout_sec=4):
                raise RuntimeError('Mode service did not become available')
            request = SetMode.Request()
            request.mode = mode
            future = mode_client.call_async(request)
            deadline = time.monotonic() + 4
            while not future.done() and time.monotonic() < deadline:
                rclpy.spin_once(node, timeout_sec=0.02)
            if not future.done() or not future.result().success:
                raise RuntimeError('Mode request failed: ' + str(mode))

        next_frame_publish_at = time.monotonic()

        class FrameResponseTimeout(RuntimeError):
            pass

        def publish_frame_once(pixels):
            nonlocal next_frame_publish_at
            # Correlate this exact input with its output: an older queued frame
            # must never satisfy a freshness or confirmation assertion.
            # Keep large best-effort image samples at the existing check's
            # 12.5 Hz source cadence instead of bursting after fast empty frames.
            while time.monotonic() < next_frame_publish_at:
                rclpy.spin_once(node, timeout_sec=max(0.0, min(
                    0.02, next_frame_publish_at - time.monotonic())))
            # The RGB path is covered by the initial streaming phase. For the
            # exact-frame lifecycle checks, send the equivalent white foreground
            # as mono8: this preserves the detector's component mask while
            # reducing large best-effort DDS samples from 4.7 MB to 1.6 MB.
            foreground = cv2.inRange(cv2.cvtColor(pixels, cv2.COLOR_RGB2HSV),
                                     (0, 0, 75), (179, 90, 255))
            frame = bridge.cv2_to_imgmsg(foreground, encoding='mono8')
            frame.header.frame_id = info.header.frame_id
            frame.header.stamp = node.get_clock().now().to_msg()
            key = stamp_key(frame.header.stamp)
            if key in armors_by_stamp:
                raise RuntimeError('Duplicate image timestamp in ROS check')
            image_pub.publish(frame)
            next_frame_publish_at = time.monotonic() + 0.08
            # Stop awaiting a dropped best-effort sample before the 0.25 s
            # track lifetime expires; a 1.2 s wait made transport loss prevent
            # the following independent frames from ever confirming a track.
            deadline = time.monotonic() + 0.18
            while key not in armors_by_stamp and time.monotonic() < deadline:
                if process.poll() is not None:
                    raise RuntimeError('Detector exited while awaiting image ' + str(key))
                rclpy.spin_once(node, timeout_sec=0.02)
            if key not in armors_by_stamp:
                summary['missing_exact_frame_responses'] += 1
                raise FrameResponseTimeout('No Armors response for exact image timestamp '
                                           + str(key))
            return armors_by_stamp[key], key

        def confirm_fixture():
            deadline = time.monotonic() + 6
            while time.monotonic() < deadline:
                try:
                    count, key = publish_frame_once(image)
                except FrameResponseTimeout:
                    continue
                if count > 0:
                    return count, key
            raise RuntimeError('Fresh fixture observations did not confirm a track')

        summary['invalid_digit_parameter_rejected'] = not set_one(
            'digit.value_min', ParameterType.PARAMETER_INTEGER, -1)
        summary['geometry_is_read_only'] = not set_one(
            'geometry.digit_width', ParameterType.PARAMETER_DOUBLE, 0.07)
        summary['oversized_integer_rejected'] = not set_one(
            'digit.value_min', ParameterType.PARAMETER_INTEGER, 4294967371)
        if not all(summary[key] for key in (
                'invalid_digit_parameter_rejected', 'geometry_is_read_only',
                'oversized_integer_rejected')):
            raise RuntimeError('Parameter validation failed')

        # Deliberately mismatch the image width while retaining valid intrinsics.
        # Then restore the original frame and verify pose output recovers.
        for mismatched in (True, False):
            phase_start = time.monotonic()
            observed = False
            while time.monotonic() - phase_start < 3:
                try:
                    count, _ = publish_frame_once(image[:, :-1] if mismatched else image)
                except FrameResponseTimeout:
                    continue
                if time.monotonic() - phase_start > 0.6:
                    observed = count == 0 if mismatched else count > 0
                    if observed:
                        break
            if not observed:
                raise RuntimeError('Calibration/image dimension gate did not behave as expected')
        summary['size_mismatch_rejected'] = True

        # A coasting prediction may aid search/debug, but a blank input must
        # produce an empty current-frame Armors message with that input's stamp.
        for attempt in range(3):
            before_blank, _ = confirm_fixture()
            try:
                blank_count, _ = publish_frame_once(np.zeros_like(image))
                recovered_count, _ = publish_frame_once(image)
                break
            except FrameResponseTimeout:
                # Best-effort inputs/outputs can be dropped. Re-establish the
                # confirmed precondition; do not substitute a different stamp.
                if attempt == 2:
                    raise
        summary['freshness_frame_counts'] = {
            'before_blank': before_blank, 'blank': blank_count, 'recovered': recovered_count}
        summary['blank_frame_no_stale_pose'] = blank_count == 0 and recovered_count > 0
        if not summary['blank_frame_no_stale_pose']:
            raise RuntimeError('Blank-frame freshness boundary failed: ' + json.dumps(
                summary['freshness_frame_counts']))

        # A parameter can change the effective color without changing the last
        # selected mode. Selecting BLUE again must invalidate that red state,
        # even though the stored service mode is already BLUE. White segmentation
        # makes the same fixture valid on both sides of this lifecycle boundary.
        for attempt in range(3):
            set_mode(1)
            blue_count, _ = confirm_fixture()
            if not set_one('detect_color', ParameterType.PARAMETER_INTEGER, 0):
                raise RuntimeError('Could not set red detect_color for mode lifecycle check')
            red_count, red_stamp = confirm_fixture()
            set_mode(1)
            try:
                first_blue_count, first_blue_stamp = publish_frame_once(image)
                # Natural track expiry would also emit an empty list and could
                # hide the mode-reset bug. Only grade a still-live red history.
                if (tracking_enabled or selection_enabled) and (first_blue_stamp - red_stamp) / 1e9 >= 0.25:
                    raise FrameResponseTimeout('Mode transition exceeded the production coast window')
                break
            except FrameResponseTimeout:
                # Retry the whole state transition. Publishing a second BLUE
                # frame here could conceal a missing first-frame reset.
                if attempt == 2:
                    raise
        summary['mode_lifecycle_frame_counts'] = {
            'confirmed_blue': blue_count, 'confirmed_red': red_count,
            'first_blue_after_mode': first_blue_count}
        summary['mode_lifecycle_stamp_gap_seconds'] = (first_blue_stamp - red_stamp) / 1e9
        summary['mode_color_change_behaves_as_configured'] = (
            first_blue_count == 0 if (tracking_enabled or selection_enabled) else first_blue_count > 0)
        if not summary['mode_color_change_behaves_as_configured']:
            raise RuntimeError('Mode transition did not match the configured 2D tracking route: '
                               + json.dumps(summary['mode_lifecycle_frame_counts']))
        confirm_fixture()
        # Keep the subscriptions and broadcaster alive until the loop finishes.
        assert subscriptions and tf
    finally:
        if node is not None:
            node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()
        if process.poll() is None:
            os.killpg(process.pid, signal.SIGINT)
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGTERM)
                process.wait(timeout=5)
        log.close()
        # The FYT logger buffers stdout until shutdown; inspect it after the child exits.
        summary['invalid_calibration_recovered'] = (
            'Invalid camera/pose configuration' in (output / 'detector.log').read_text()
            and summary['armors'] > 0)
        (output / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n')
    if not summary['invalid_calibration_recovered']:
        raise RuntimeError('Invalid calibration recovery was not observed')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()

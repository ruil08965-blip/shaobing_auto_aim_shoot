#!/usr/bin/env python3
"""Check virtual self-aim launch, digit detection and downstream tracking, without hardware."""
import json
import os
from pathlib import Path
import signal
import subprocess
import time

import cv2
from cv_bridge import CvBridge
import numpy as np
import rclpy
from rclpy.duration import Duration
from rclpy.qos import qos_profile_sensor_data
from rm_interfaces.msg import Armors, Target
from sensor_msgs.msg import CameraInfo, Image
from tf2_ros import Buffer, TransformListener
import yaml


def main():
    os.environ['ROS_DOMAIN_ID'] = '181'
    os.environ['ROS_LOCALHOST_ONLY'] = '1'
    root = Path(__file__).resolve().parents[1]
    output = root / 'log/verification'
    output.mkdir(parents=True, exist_ok=True)
    log = (output / 'virtual-launch.log').open('w')
    process = subprocess.Popen([
        'ros2', 'launch', 'rm_bringup', 'auto_aim.launch.py',
        'camera:=false', 'virtual_serial:=true'], stdout=log, stderr=subprocess.STDOUT,
        start_new_session=True)
    node = None
    summary = {'camera_started': False, 'virtual_serial': True,
               'tf': 'odom -> camera_optical_frame', 'armors': 0, 'tracking': False,
               'fixture_not_a_metric_accuracy_measurement': True}
    try:
        rclpy.init()
        node = rclpy.create_node('workspace_environment_smoke')
        buffer = Buffer()
        listener = TransformListener(buffer, node)
        expected = {'armor_detector', 'armor_solver', 'serial_driver', 'robot_state_publisher'}
        deadline = time.monotonic() + 15
        while time.monotonic() < deadline:
            if process.poll() is not None:
                raise RuntimeError(f'Launch exited: {process.returncode}')
            rclpy.spin_once(node, timeout_sec=0.1)
            names = set(node.get_node_names())
            if expected <= names and buffer.can_transform(
                    'odom', 'camera_optical_frame', rclpy.time.Time()):
                break
        else:
            raise RuntimeError(f'Missing nodes or TF: {sorted(names)}')
        assert 'camera_driver' not in names
        config = yaml.safe_load((root / 'JF_vision/rm_bringup/config/camera_info.yaml').read_text())
        info = CameraInfo()
        info.width, info.height = config['image_width'], config['image_height']
        info.distortion_model = config['distortion_model']
        info.k = config['camera_matrix']['data']
        info.d = config['distortion_coefficients']['data']
        info.header.frame_id = 'camera_optical_frame'
        digit = cv2.imread(str(root / 'JF_vision/rm_auto_aim/armor_detector/docs/led_3_mask.png'), cv2.IMREAD_GRAYSCALE)
        if digit is None:
            raise RuntimeError('Missing LED digit fixture')
        # Uniform blue emitter for default AUTO_AIM_BLUE. Training greys are
        # resampling weights, not physical RGB brightness measurements.
        x0, y0, width, height = cv2.boundingRect(cv2.findNonZero(digit))
        digit = cv2.resize(digit[y0:y0 + height, x0:x0 + width], (160, 320))
        _, digit = cv2.threshold(digit, 100, 255, cv2.THRESH_BINARY)
        image = np.zeros((info.height, info.width, 3), np.uint8)
        y, x = (info.height - digit.shape[0]) // 2, (info.width - digit.shape[1]) // 2
        image[y:y + digit.shape[0], x:x + digit.shape[1], 0] = digit
        bridge = CvBridge()
        info_pub = node.create_publisher(CameraInfo, '/camera_info', qos_profile_sensor_data)
        image_pub = node.create_publisher(Image, '/image_raw', qos_profile_sensor_data)

        def on_armors(msg):
            summary['armors'] = max(summary['armors'], len(msg.armors))
            if msg.armors:
                assert all(armor.number == '3' and armor.type == 'small' for armor in msg.armors)

        def on_target(msg):
            if msg.tracking:
                summary['tracking'] = True
                summary['target_id'] = msg.id

        def on_image(msg):
            result = bridge.imgmsg_to_cv2(msg, desired_encoding='bgr8')
            cv2.putText(result, 'OFFLINE FIXTURE - NOT A REAL DISTANCE MEASUREMENT',
                        (20, result.shape[0] - 25), cv2.FONT_HERSHEY_SIMPLEX, 0.65,
                        (0, 160, 255), 2)
            cv2.imwrite(str(output / 'digit-auto-aim.png'), result)
            summary['result_image_saved'] = True

        subscriptions = [
            node.create_subscription(Armors, '/armor_detector/armors', on_armors,
                                     qos_profile_sensor_data),
            node.create_subscription(Target, '/armor_solver/target', on_target,
                                     qos_profile_sensor_data),
            node.create_subscription(Image, '/armor_detector/result_img', on_image,
                                     qos_profile_sensor_data),
        ]
        deadline = time.monotonic() + 12
        while time.monotonic() < deadline:
            if process.poll() is not None:
                raise RuntimeError('Virtual launch exited during digit replay')
            # Dynamic virtual TF is available slightly behind wall time.
            info.header.stamp = (node.get_clock().now() - Duration(seconds=0.05)).to_msg()
            info_pub.publish(info)
            frame = bridge.cv2_to_imgmsg(image, encoding='bgr8')
            frame.header = info.header
            image_pub.publish(frame)
            rclpy.spin_once(node, timeout_sec=0.08)
            if summary['armors'] and summary['tracking'] and summary.get('result_image_saved'):
                break
        assert subscriptions and listener
        if not (summary['armors'] and summary['tracking'] and summary.get('result_image_saved')):
            raise RuntimeError('Digit/self-aim integration incomplete: ' + json.dumps(summary))
        topics = dict(node.get_topic_names_and_types())
        assert '/armor_detector/debug_lights' not in topics
        summary.update({'nodes': sorted(expected), 'passed': True})
    finally:
        if node:
            node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()
        if process.poll() is None:
            os.killpg(process.pid, signal.SIGINT)
            try:
                process.wait(timeout=8)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGTERM)
                process.wait(timeout=5)
        log.close()
        (output / 'digit-auto-aim.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(json.dumps(summary, ensure_ascii=False))


if __name__ == '__main__':
    main()

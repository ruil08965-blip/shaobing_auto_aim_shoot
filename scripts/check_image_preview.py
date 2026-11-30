#!/usr/bin/env python3
"""Exercise the image viewer with isolated ROS publishers, without camera or GUI.

Run after sourcing scripts/env_auto_aim.bash. Uses loopback DDS domain 193.
"""

import os
from pathlib import Path
import subprocess
import sys
import time

import cv2
import numpy as np
from cv_bridge import CvBridge
import rclpy
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import CompressedImage, Image


def main():
    os.environ['ROS_DOMAIN_ID'] = '193'
    os.environ['ROS_LOCALHOST_ONLY'] = '1'
    cv2.setNumThreads(1)
    rclpy.init()
    node = rclpy.create_node('image_preview_check_' + str(os.getpid()))
    viewer = Path(__file__).resolve().with_name('view_image.py')
    bridge = CvBridge()
    fixture = np.zeros((1080, 1440), dtype=np.uint8)
    fixture[180:900, 600:840] = 240
    raw = bridge.cv2_to_imgmsg(fixture, encoding='mono8')
    small_raw = bridge.cv2_to_imgmsg(fixture[0:480, 0:640], encoding='mono8')
    packets = {}
    for kind, extension in [('jpeg', '.jpg'), ('png', '.png')]:
        ok, encoded = cv2.imencode(extension, fixture)
        if not ok:
            raise RuntimeError('Cannot encode ' + kind + ' fixture')
        packet = CompressedImage()
        packet.format = kind
        packet.data = encoded.tobytes()
        packets[kind] = packet
    bad = CompressedImage()
    bad.format = 'jpeg'
    # Valid JPEG magic reaches the decoder, but there is no image between markers.
    bad.data = b'\xff\xd8\xff\xd9'
    cases = [
        # Wrong transport preference is observable: raw has a different source size.
        ('compressed_preferred', [], True, True, 'jpeg', '/compressed', '1440x1080'),
        ('raw_only_fallback', [], True, False, 'jpeg', '', '1440x1080'),
        ('direct_compressed_name', [], False, True, 'png', '/compressed', '1440x1080'),
        ('explicit_compressed_once', ['--transport', 'compressed'], False, True,
         'jpeg', '/compressed', '1440x1080'),
        ('raw_forced', ['--transport', 'raw'], True, True, 'jpeg', '', '640x480'),
        ('late_raw_publisher', [], True, False, 'jpeg', '', '1440x1080'),
        # The raw publisher exists but sends nothing until compressed appears.
        ('late_compressed_upgrade', [], True, True, 'jpeg', '/compressed', '1440x1080'),
        ('invalid_compressed_timeout', [], False, True, 'invalid', '/compressed', None),
    ]
    failures = []
    try:
        for index, (name, flags, with_raw, with_compressed, kind, suffix, source) in enumerate(cases):
            topic = f'/preview_check_{os.getpid()}/case_{index}'
            argument = topic + ('/compressed' if name in (
                'direct_compressed_name', 'explicit_compressed_once') else '')
            publishers = []
            raw_pub = compressed_pub = None

            def create_publishers(include_compressed=True):
                nonlocal raw_pub, compressed_pub
                if with_raw and raw_pub is None:
                    raw_pub = node.create_publisher(Image, topic, qos_profile_sensor_data)
                    publishers.append(raw_pub)
                if with_compressed and include_compressed and compressed_pub is None:
                    compressed_pub = node.create_publisher(
                        CompressedImage, topic + '/compressed', qos_profile_sensor_data)
                    publishers.append(compressed_pub)

            if name != 'late_raw_publisher':
                create_publishers(name != 'late_compressed_upgrade')
            timeout = 1.5 if source is None else 5.0
            process = subprocess.Popen(
                [sys.executable, str(viewer), argument, '--check', '--timeout', str(timeout)] + flags,
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            start = time.monotonic()
            reached_raw = False
            reached_compressed = False
            try:
                while process.poll() is None and time.monotonic() - start < timeout + 4:
                    elapsed = time.monotonic() - start
                    if name == 'late_raw_publisher' and elapsed >= 0.8:
                        create_publishers()
                    if name == 'late_compressed_upgrade' and raw_pub is not None:
                        reached_raw = reached_raw or raw_pub.get_subscription_count() > 0
                        if reached_raw and elapsed >= 0.8:
                            create_publishers()
                    if raw_pub is not None and name != 'late_compressed_upgrade':
                        raw_pub.publish(small_raw if with_compressed else raw)
                    if compressed_pub is not None:
                        reached_compressed = (reached_compressed or
                                              compressed_pub.get_subscription_count() > 0)
                        compressed_pub.publish(bad if kind == 'invalid' else packets[kind])
                    rclpy.spin_once(node, timeout_sec=0.04)
                if process.poll() is None:
                    process.kill()
                    output = process.communicate(timeout=3)[0]
                    raise AssertionError('Viewer did not exit within its bounded timeout: ' + output)
                output = process.communicate(timeout=3)[0]
                if source is None:
                    assert process.returncode != 0, output
                    assert reached_compressed, 'Invalid stream never reached a subscription: ' + output
                    assert 'Image conversion failed:' in output, output
                    assert 'No valid image received' in output, output
                    assert time.monotonic() - start < timeout + 3, output
                else:
                    assert process.returncode == 0, output
                    assert f'OK: {topic + suffix},' in output, output
                    assert 'source=' + source in output, output
                    assert 'preview=1280x720' in output, output
                    assert 'content=960x720 offset=160,0' in output, output
                    if name == 'late_compressed_upgrade':
                        assert reached_raw, 'Never exercised fallback before compressed appeared'
                print('PASS ' + name)
            except (AssertionError, RuntimeError) as error:
                failures.append(name + ': ' + str(error))
                print('FAIL ' + failures[-1])
            finally:
                if process.poll() is None:
                    process.kill()
                    process.communicate(timeout=3)
                for publisher in publishers:
                    node.destroy_publisher(publisher)
        if failures:
            raise RuntimeError(f'{len(failures)} / {len(cases)} image preview cases failed')
        print(f'Image preview check passed: {len(cases)} cases; loopback domain193; no GUI/hardware')
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()

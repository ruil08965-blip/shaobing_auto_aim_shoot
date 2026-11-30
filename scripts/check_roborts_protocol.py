#!/usr/bin/env python3
"""Exercise the real ROS driver through a PTY; never opens a hardware serial port.

Run after sourcing scripts/env_auto_aim.bash. The receive fixtures were generated
using append_crc16/append_crc32 in the supplied firmware's mf_crc.c.
"""

import math
import os
from pathlib import Path
import select
import signal
import struct
import subprocess
import tempfile
import time

import rclpy
from rcl_interfaces.msg import Parameter, ParameterType, ParameterValue
from rcl_interfaces.srv import SetParameters
from rclpy.qos import qos_profile_sensor_data
from roborts_msgs.msg import Rpy
from rm_interfaces.msg import GimbalCmd
from tf2_ros import Buffer, TransformListener
import yaml


INFO_FRAME = bytes.fromhex('aa18000001030000010014cf010315037b00c8012b7ee4e6')
RPY_FRAME = bytes.fromhex('aa18000001ff0000010044db080300003200c8001fbd1d39')


def crc(data, bits, polynomial):
    value = 0x3AA3
    for byte in data:
        value ^= byte
        for _ in range(8):
            value = (value >> 1) ^ (polynomial if value & 1 else 0)
    return value & ((1 << bits) - 1)


def valid_frame(frame):
    return (crc(frame[:10], 16, 0xA001) == struct.unpack_from('<H', frame, 10)[0]
            and crc(frame[:-4], 32, 0xEDB88320) == struct.unpack_from('<I', frame, len(frame)-4)[0])


def main():
    assert valid_frame(INFO_FRAME) and valid_frame(RPY_FRAME), 'Firmware CRC fixtures disagree'
    os.environ.setdefault('ROS_DOMAIN_ID', '174')
    os.environ['ROS_LOCALHOST_ONLY'] = '1'
    root = Path(__file__).resolve().parents[1]
    output = root / 'log' / 'roborts_protocol_check.log'
    output.parent.mkdir(exist_ok=True)
    master, slave = os.openpty()
    slave_path = os.ttyname(slave)
    assert slave_path.startswith('/dev/pts/'), 'Test must use a simulated serial port'
    os.set_blocking(master, False)
    packets = []
    receive_buffer = bytearray()
    feedback = []
    process = None
    node = None
    with tempfile.TemporaryDirectory(prefix='roborts-check-') as directory, output.open('w') as log:
        config = Path(directory) / 'base.yaml'
        config.write_text(yaml.safe_dump({
            'roborts_base': {'ros__parameters': {
                'serial_port': slave_path, 'baud_rate': 115200, 'load_module': ['gimbal']}},
            'gimbal': {'ros__parameters': {'timestamp_offset': 0.006, 'enable_control': False}},
        }))
        try:
            process = subprocess.Popen([
                'ros2', 'launch', 'rm_bringup', 'auto_aim.launch.py',
                'virtual_serial:=false', 'camera:=false', f'roborts_params:={config}',
            ], stdout=log, stderr=subprocess.STDOUT, cwd=root, start_new_session=True)
            rclpy.init()
            node = rclpy.create_node('roborts_protocol_check')
            subscription = node.create_subscription(Rpy, '/recive_angle_', feedback.append, 10)
            publisher = node.create_publisher(GimbalCmd, '/armor_solver/cmd_gimbal', qos_profile_sensor_data)
            tf_buffer = Buffer()
            listener = TransformListener(tf_buffer, node)

            def tick():
                if process.poll() is not None:
                    raise RuntimeError(f'Launch exited; see {output}')
                rclpy.spin_once(node, timeout_sec=0.01)
                if select.select([master], [], [], 0)[0]:
                    receive_buffer.extend(os.read(master, 8192))
                while len(receive_buffer) >= 12:
                    if receive_buffer[0] != 0xAA:
                        del receive_buffer[0]
                        continue
                    length = struct.unpack_from('<H', receive_buffer, 1)[0] & 0x3FF
                    if length < 18 or length > 1023:
                        del receive_buffer[0]
                        continue
                    if len(receive_buffer) < length:
                        break
                    frame = bytes(receive_buffer[:length])
                    del receive_buffer[:length]
                    assert valid_frame(frame), 'Outbound frame has incorrect CRC'
                    packets.append((struct.unpack_from('<H', frame, 12)[0], frame[14:-4]))

            def pump(seconds, frame=None, command=None):
                end = time.monotonic() + seconds
                next_send = 0
                while time.monotonic() < end:
                    if time.monotonic() >= next_send:
                        if frame is not None:
                            os.write(master, frame)
                        if command is not None:
                            publisher.publish(command)
                        next_send = time.monotonic() + 0.03
                    tick()

            startup_deadline = time.monotonic() + 15
            while time.monotonic() < startup_deadline:
                tick()
                if node.count_publishers('/recive_angle_') and node.count_subscribers('/armor_solver/cmd_gimbal') >= 1:
                    break
            else:
                raise AssertionError('RoboRTS/solver nodes did not start')

            corrupted = bytearray(INFO_FRAME)
            corrupted[-1] ^= 1
            pump(0.5, corrupted)
            assert not feedback, 'Driver accepted feedback with a bad CRC'

            # USB may divide a protocol frame into multiple reads.
            os.write(master, INFO_FRAME[:8])
            pump(0.05)
            os.write(master, INFO_FRAME[8:])
            pump(0.6, INFO_FRAME)
            assert feedback and math.isclose(feedback[-1].pitch, 12.3, abs_tol=1e-4)
            assert math.isclose(feedback[-1].yaw, 45.6, abs_tol=1e-4)
            pump(0.2, RPY_FRAME)
            pump(0.4, INFO_FRAME)
            transform = tf_buffer.lookup_transform('odom', 'camera_optical_frame', rclpy.time.Time())
            assert transform.child_frame_id == 'camera_optical_frame'
            print('PASS: firmware CRC frames, fragmented feedback, degrees and full camera TF')

            command = GimbalCmd()
            command.pitch, command.yaw = 12.5, -45.0
            command.yaw_diff, command.pitch_diff = -1.0, 0.5
            command.distance, command.fire_advice = 3.0, False
            pump(0.4, INFO_FRAME, command)
            assert not any(cmd == 0x0306 for cmd, _ in packets), 'Feedback-only mode sent controls'
            print('PASS: feedback-only mode suppresses gimbal control')

            client = node.create_client(SetParameters, '/gimbal/set_parameters')
            assert client.wait_for_service(timeout_sec=5)
            request = SetParameters.Request(parameters=[Parameter(
                name='enable_control', value=ParameterValue(type=ParameterType.PARAMETER_BOOL, bool_value=True))])
            future = client.call_async(request)
            end = time.monotonic() + 5
            while not future.done() and time.monotonic() < end:
                pump(0.05, INFO_FRAME)
            assert future.done() and future.result().results[0].successful
            pump(0.6, INFO_FRAME, command)
            commands = [payload for cmd, payload in packets if cmd == 0x0306]
            assert commands and commands[-1] == struct.pack('<hhhhhB', 125, -450, -10, 5, 3000, 0)
            assert not any(cmd == 0x0305 for cmd, _ in packets), 'Driver synthesized a shooting command'
            print('PASS: best-effort ROS command -> 29-byte 0x0306 frame and correct field scales')

            count = len(commands)
            command.pitch = float('nan')
            pump(0.4, INFO_FRAME, command)
            assert len([1 for cmd, _ in packets if cmd == 0x0306]) == count
            print('PASS: invalid floating-point commands rejected')
            print(f'Log: {output}')
        finally:
            if node is not None:
                node.destroy_node()
            if rclpy.ok():
                rclpy.shutdown()
            if process is not None and process.poll() is None:
                os.killpg(process.pid, signal.SIGINT)
                try:
                    process.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGTERM)
                    process.wait(timeout=5)
            os.close(slave)
            os.close(master)


if __name__ == '__main__':
    main()

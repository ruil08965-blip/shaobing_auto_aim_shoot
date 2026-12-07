#!/usr/bin/env python3
"""Replay 27-season referee frames over a PTY and assert published topic fields.

The frame layout follows the RoboRTS SDK header (12 bytes) plus a 2-byte
cmd_id/cmd_set prefix, the command payload and a trailing CRC32. CRC values are
generated with the same IBM/Common polynomials used by roborts_sdk.

Run after sourcing the workspace environment:

    python3 scripts/check_referee_protocol.py
"""

import os
import select
import struct
import subprocess
import sys
import tempfile
import time

import rclpy
import yaml
from roborts_msgs.msg import (
    FieldEvent,
    GameResult,
    GameRobotBullet,
    GameRobotHP,
    GameStatus,
    GameZoneArray,
    RobotDamage,
    RobotHeat,
    RobotSentryStatus,
    RobotShoot,
    RobotStatus,
)


def crc(data, bits, polynomial):
    value = 0x3AA3
    for byte in data:
        value ^= byte
        for _ in range(8):
            value = (value >> 1) ^ (polynomial if value & 1 else 0)
    return value & ((1 << bits) - 1)


def make_frame(cmd_set, cmd_id, payload, sender=0x01, receiver=0x03):
    length = 12 + 2 + len(payload) + 4
    header = (0xAA | (length << 8)).to_bytes(4, 'little') + (sender | (receiver << 8)).to_bytes(4, 'little') + b'\x00' * 4
    frame = header + bytes([cmd_id, cmd_set]) + payload
    frame = frame[:10] + crc(frame[:10], 16, 0xA001).to_bytes(2, 'little') + frame[12:]
    return frame + crc(frame, 32, 0xEDB88320).to_bytes(4, 'little')


EVENT_DATA = (1
              | (2 << 1) | (1 << 3)
              | (2 << 5) | (1 << 8) | (3 << 11) | (4 << 14)
              | (1 << 17) | (1 << 18) | (2 << 20)
              | (3 << 22) | (1 << 25) | (0 << 28) | (1 << 30))
EVENT_DATA_2 = (1
                | (2 << 2) | (123 << 4) | (3 << 13)
                | (1 << 16) | (1 << 18) | (2 << 20) | (2 << 22)
                | (3 << 24) | (1 << 26))


def build_frames():
    status_payload = struct.pack('<BHQ', (4 << 4) | 4, 187, 1700000000)
    assert len(status_payload) == 11
    result_payload = struct.pack('<B', 2)
    assert len(result_payload) == 1
    hp = struct.pack('<HHHHhHHHHHHH', 800, 0, 600, 550, -120, 400, 1500, 5000, 1400, 4800, 35, 28)
    assert len(hp) == 24
    status = struct.pack('<BBHHHHHfB', 7, 3, 400, 400, 40, 200, 80, 28.5, 0x07)
    assert len(status) == 17
    hurt = struct.pack('<BHhh', 0x03, 1234, -55, 120)
    assert len(hurt) == 7
    shoot = struct.pack('<BBBf', 1, 1, 18, 27.3)
    assert len(shoot) == 7
    info = (100 & 0x7FF) | (2 << 11) | (1 << 15) | (1 << 19) | (1 << 20) | (50 << 21)
    info2 = (300 << 1) | (1 << 12) | (1 << 14) | (1 << 15)
    info3 = 30 | (20 << 8) | (10 << 16) | (15 << 32) | (5 << 40) | (2 << 48)
    sentry = struct.pack('<IHQ', info, info2, info3)
    assert len(sentry) == 14
    heat = struct.pack('<HHfHHH', 0, 0, 0.0, 60, 150, 0)
    assert len(heat) == 14
    field_event = struct.pack('<II', EVENT_DATA, EVENT_DATA_2)
    assert len(field_event) == 8
    allowance = struct.pack('<HHHH', 150, 20, 400, 50)
    assert len(allowance) == 8
    return [
        make_frame(0x40, 0x01, status_payload),
        make_frame(0x40, 0x02, result_payload),
        make_frame(0x40, 0x03, hp),
        make_frame(0x41, 0x01, field_event),
        make_frame(0x42, 0x08, allowance),
        make_frame(0x42, 0x01, status),
        make_frame(0x42, 0x02, heat),
        make_frame(0x42, 0x06, hurt),
        make_frame(0x42, 0x07, shoot),
        make_frame(0x42, 0x0D, sentry),
    ]


def main():
    os.environ.setdefault('ROS_DOMAIN_ID', '175')
    os.environ['ROS_LOCALHOST_ONLY'] = '1'
    # libroborts_sdk.so is installed inside the package lib dir, which is not
    # always exported by the generated setup script.
    from ament_index_python.packages import get_package_prefix
    prefix = get_package_prefix('roborts_base')
    node_libs = os.path.join(prefix, 'lib', 'roborts_base')
    os.environ['LD_LIBRARY_PATH'] = ':'.join(
        [node_libs, os.path.join(prefix, 'lib'), os.environ.get('LD_LIBRARY_PATH', '')])
    master, slave = os.openpty()
    slave_path = os.ttyname(slave)
    os.set_blocking(master, False)

    received = {}
    process = None
    with tempfile.TemporaryDirectory(prefix='referee27-') as directory:
        config = os.path.join(directory, 'base.yaml')
        with open(config, 'w') as handle:
            yaml.safe_dump({'roborts_base': {'ros__parameters': {
                'serial_port': slave_path, 'baud_rate': 115200,
                'load_module': ['referee_system']}}}, handle)
        log = open(os.path.join(directory, 'node.log'), 'w')
        try:
            process = subprocess.Popen(
                ['ros2', 'run', 'roborts_base', 'roborts_base_node', '--ros-args',
                 '--params-file', config],
                stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
            rclpy.init()
            node = rclpy.create_node('referee27_check')

            def keep(msg):
                received[msg.__class__.__name__] = msg

            topics = {
                GameStatus: 'game_status', GameResult: 'game_result',
                GameRobotHP: 'game_robot_hp', FieldEvent: 'field_event',
                GameZoneArray: 'game_zone_array_status',
                GameRobotBullet: 'game_robot_bullet', RobotStatus: 'robot_status',
                RobotHeat: 'robot_heat', RobotDamage: 'robot_damage',
                RobotShoot: 'robot_shoot', RobotSentryStatus: 'robot_sentry',
            }
            for cls, topic in topics.items():
                node.create_subscription(cls, '/' + topic, keep, 10)

            frames = build_frames()
            deadline = time.time() + 20.0
            while time.time() < deadline and len(received) < len(topics):
                if process.poll() is not None:
                    log.flush()
                    print(open(log.name).read()[-3000:])
                    raise RuntimeError('roborts_base_node exited')
                if select.select([master], [], [], 0)[0]:
                    os.read(master, 8192)
                for frame in frames:
                    os.write(master, frame)
                rclpy.spin_once(node, timeout_sec=0.05)

            node.destroy_node()
            rclpy.shutdown()
        finally:
            if process and process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
            log.close()

    if len(received) != 11:
        print(f'MISSING: {sorted(received)}')
        return 1

    gs = received['GameStatus']
    assert (gs.game_status, gs.remaining_time) == (4, 187), gs
    assert received['GameResult'].result == 2, received['GameResult']

    hp = received['GameRobotHP']
    assert (hp.ally_1_robot_hp, hp.reserved, hp.ally_3_robot_hp, hp.ally_4_robot_hp) == (800, 0, 600, 550), hp
    assert hp.damage_difference == -120, hp.damage_difference
    assert (hp.ally_7_robot_hp, hp.ally_outpost_hp, hp.ally_base_hp) == (400, 1500, 5000), hp
    assert (hp.ally_outpost_b_hp, hp.enemy_base_hp) == (1400, 4800), hp
    assert (hp.ally_control_degree, hp.enemy_control_degree) == (35, 28), hp

    fe = received['FieldEvent']
    assert (fe.event_data, fe.event_data_2) == (EVENT_DATA, EVENT_DATA_2), 'raw bits not forwarded'
    assert (fe.ally_supply_zone, fe.small_rune_state, fe.big_rune_state) == (1, 2, 1), fe
    assert (fe.r_fortress_buff, fe.b_fortress_buff, fe.r_base_buff, fe.b_base_buff) == (2, 1, 3, 4), fe
    assert (fe.highland_buff, fe.r_center_highland_buff, fe.b_center_highland_buff) == (1, 1, 2), fe
    assert (fe.r_outpost_buff, fe.b_outpost_buff) == (3, 1), fe
    assert (fe.r_outpost_control, fe.b_outpost_control) == (0, 1), fe
    assert (fe.r_base_control, fe.b_base_control) == (1, 2), fe
    assert (fe.enemy_dart_hit_time, fe.enemy_dart_hit_target) == (123, 3), fe
    assert (fe.r_highland_zone, fe.r_highland_control) == (1, 1), fe
    assert (fe.b_highland_zone, fe.b_highland_control) == (2, 2), fe
    assert (fe.center_zone, fe.center_control) == (3, 1), fe

    zones = received['GameZoneArray']
    assert [(z.zone_id, z.activation, z.control, z.active) for z in zones.zone] == [
        (1, 1, 0, True), (2, 1, 1, True), (3, 2, 2, True),
        (4, 3, 1, True), (5, 3, 0, True), (6, 1, 1, True),
    ], [(z.zone_id, z.activation, z.control, z.active) for z in zones.zone]

    allowance_msg = received['GameRobotBullet']
    assert (allowance_msg.projectile_allowance_17mm, allowance_msg.projectile_allowance_42mm) == (150, 20), allowance_msg
    assert (allowance_msg.remaining_gold_coin, allowance_msg.projectile_allowance_fortress) == (400, 50), allowance_msg

    st = received['RobotStatus']
    assert (st.robot_id, st.robot_level, st.current_hp, st.maximum_hp) == (7, 3, 400, 400), st
    assert abs(st.bullet_speed_limit - 28.5) < 1e-5, st.bullet_speed_limit
    assert st.power_management_gimbal_output and st.power_management_chassis_output and st.power_management_shooter_output, st

    heat = received['RobotHeat']
    assert (heat.buffer_energy, heat.shooter_17mm_barrel_heat) == (60, 150), heat

    dmg = received['RobotDamage']
    assert (dmg.damage_source, dmg.damage_type) == (3, 0), dmg
    assert (dmg.hit_sequence, dmg.hit_position_x, dmg.hit_position_y) == (1234, -55, 120), dmg

    shot = received['RobotShoot']
    assert (shot.bullet_type, shot.shooter_number, shot.frequency) == (1, 1, 18), shot
    assert abs(shot.speed - 27.3) < 1e-5, shot.speed

    sp = received['RobotSentryStatus']
    assert sp.allowed_fire_count == 100, sp.allowed_fire_count
    assert (sp.remote_fire_exchange_count, sp.remote_health_exchange_count) == (2, 1), sp
    assert sp.can_confirm_free_revive and sp.can_exchange_immediate_revive, sp
    assert sp.immediate_revive_cost == 50, sp.immediate_revive_cost
    assert not sp.is_out_of_combat, sp.is_out_of_combat
    assert sp.team_17mm_fire_remaining == 300, sp.team_17mm_fire_remaining
    assert (sp.posture, sp.rune_can_activate, sp.posture_enhanced) == (1, True, True), sp
    assert (sp.attack_posture_remain_time, sp.defense_posture_remain_time, sp.move_posture_remain_time) == (30, 20, 10), sp
    assert (sp.enhanced_attack_remain_time, sp.enhanced_defense_remain_time, sp.enhanced_move_remain_time) == (15, 5, 2), sp

    print('OK: all 10 27-season referee commands decoded and published correctly')
    return 0


if __name__ == '__main__':
    sys.exit(main())

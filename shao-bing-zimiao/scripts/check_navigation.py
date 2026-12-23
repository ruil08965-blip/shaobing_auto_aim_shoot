#!/usr/bin/env python3
"""Validate map activation and behavior-tree/plugin loading without hardware."""

import os
from pathlib import Path
import signal
import subprocess
import time

os.environ.update(ROS_DOMAIN_ID='188', ROS_LOCALHOST_ONLY='1')

import rclpy
from ament_index_python.packages import get_package_share_directory
from lifecycle_msgs.srv import GetState
from nav_msgs.msg import OccupancyGrid


def stop(process):
    if process.poll() is None:
        os.killpg(process.pid, signal.SIGINT)
        try:
            process.wait(timeout=6)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGTERM)
            process.wait(timeout=4)


def main():
    output = Path(__file__).resolve().parents[1] / 'log/verification'
    output.mkdir(parents=True, exist_ok=True)
    rclpy.init()
    node = rclpy.create_node('navigation_environment_check')
    maps = []
    subscription = node.create_subscription(OccupancyGrid, '/map', maps.append, 10)
    map_path = Path(get_package_share_directory('rm_nav_bringup')) / 'map/RMUL_2026.yaml'
    try:
        with (output / 'map-server.log').open('w') as log:
            process = subprocess.Popen([
                'ros2', 'launch', 'rm_navigation', 'map_server_launch.py',
                f'map:={map_path}', 'use_sim_time:=false'],
                stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
            try:
                client = node.create_client(GetState, '/map_server/get_state')
                deadline = time.monotonic() + 15
                active = False
                while time.monotonic() < deadline:
                    if process.poll() is not None:
                        raise RuntimeError('Map server exited; inspect map-server.log')
                    rclpy.spin_once(node, timeout_sec=0.1)
                    if client.service_is_ready():
                        future = client.call_async(GetState.Request())
                        rclpy.spin_until_future_complete(node, future, timeout_sec=1)
                        if future.done() and future.result():
                            active = future.result().current_state.id == 3
                    if active and maps and maps[-1].data:
                        break
                else:
                    raise RuntimeError('Map server did not activate/publish its map')
                print('PASS: map resource loaded, map server active, /map received', flush=True)
            finally:
                stop(process)
        with (output / 'behavior-tree.log').open('w') as log:
            process = subprocess.Popen(['ros2', 'run', 'rm_behavior_tree', 'rm_behavior_tree'],
                                       stdout=log, stderr=subprocess.STDOUT,
                                       start_new_session=True)
            try:
                deadline = time.monotonic() + 4
                while time.monotonic() < deadline:
                    rclpy.spin_once(node, timeout_sec=0.1)
                    if process.poll() is not None:
                        raise RuntimeError('Behavior tree/plugin load failed')
                assert 'update_msg' in node.get_node_names()
                print('PASS: default behavior tree and its plugins loaded', flush=True)
            finally:
                stop(process)
    finally:
        node.destroy_subscription(subscription)
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()

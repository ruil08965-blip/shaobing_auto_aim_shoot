#!/usr/bin/env python3
"""每秒打印一次云台指令，方便肉眼观察 yaw 是否 180° 反常。

用法（先启动自瞄）:
  python3 scripts/watch_gimbal_cmd.py            # 每秒 1 行
  python3 scripts/watch_gimbal_cmd.py --period 0.5
  python3 scripts/watch_gimbal_cmd.py --once     # 只打印一次
Ctrl+C 停止。
"""

import argparse
import sys
import time

import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data

try:
    from rm_interfaces.msg import GimbalCmd
except ImportError:
    GimbalCmd = None


class Watcher(Node):
    def __init__(self):
        super().__init__("watch_gimbal_cmd")
        self.last = None
        self.count = 0
        self.create_subscription(
            GimbalCmd, "/armor_solver/gimbal_cmd", self.callback, qos_profile_sensor_data
        )

    def callback(self, msg):
        self.last = msg
        self.count += 1


def main() -> int:
    parser = argparse.ArgumentParser(description="每秒打印一次云台指令")
    parser.add_argument("--period", type=float, default=1.0, help="打印周期（秒）")
    parser.add_argument("--once", action="store_true", help="只打印一次后退出")
    args = parser.parse_args()
    if GimbalCmd is None:
        print("缺少 GimbalCmd 消息；请先 source 环境或编译 rm_interfaces。", file=sys.stderr)
        return 2

    rclpy.init()
    node = Watcher()
    try:
        deadline = time.monotonic() + 5.0
        while node.last is None and time.monotonic() < deadline and rclpy.ok():
            rclpy.spin_once(node, timeout_sec=0.1)
        if node.last is None:
            print("5 秒内没收到 /armor_solver/gimbal_cmd：自瞄没启动或没识别到目标。", file=sys.stderr)
            return 1
        while rclpy.ok():
            before = node.count
            rclpy.spin_once(node, timeout_sec=0.1)
            if node.last is None:
                continue
            msg = node.last
            print(
                f"yaw={msg.yaw:8.2f}  pitch={msg.pitch:7.2f}  distance={msg.distance:5.2f}m  "
                f"fire={str(msg.fire_advice):5s}  (msg_count={before})",
                flush=True,
            )
            if args.once:
                return 0
            time.sleep(args.period)
    except KeyboardInterrupt:
        return 130
    finally:
        node.destroy_node()
        rclpy.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""记录角点稳定化逐帧数据到 CSV，用于离线对比 raw（原始检测）与 used（送 PnP）。

订阅 `/armor_detector/debug_stabilization`（有订阅者才发布），每个目标一行：
stamp_ns, number, status, used_in_pose, filtered, alpha, lag_px, raw_x0..raw_y3,
used_x0..used_y3。用于：
- 静止场景：计算 raw vs used 四角标准差，验证滤波实际降噪量；
- 慢转/快转：计算 used 相对 raw 的滞后，判断是否拖慢；
- 检查 filtered=false 的比例（是否频繁回退/重置）。

用法（先启动自瞄，保持 target 在画面内）:
  python3 scripts/aim_record_stabilization.py --seconds 10
  python3 scripts/aim_record_stabilization.py --seconds 10 --output log/stab.csv
"""

import argparse
import csv
import math
import sys
import time
from datetime import datetime
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]

import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data

try:
    from rm_interfaces.msg import DebugStabilization
except ImportError:
    DebugStabilization = None


class Recorder(Node):
    def __init__(self, max_rows: int):
        super().__init__("aim_record_stabilization")
        self.rows = []
        self.max_rows = max(1, max_rows)
        self.dropped = 0
        self.create_subscription(
            DebugStabilization,
            "/armor_detector/debug_stabilization",
            self.callback,
            qos_profile_sensor_data,
        )

    def callback(self, msg):
        if len(self.rows) >= self.max_rows:
            self.dropped += 1
            return
        stamp_ns = int(msg.header.stamp.sec) * 1_000_000_000 + int(msg.header.stamp.nanosec)
        for target in msg.targets:
            row = [
                stamp_ns,
                str(target.number),
                int(target.status),
                bool(target.used_in_pose),
                bool(target.filtered),
                float(target.filter_alpha),
                float(target.filter_lag_px),
            ]
            row.extend(float(value) for value in target.raw_corners)
            row.extend(float(value) for value in target.used_corners)
            self.rows.append(row)

    def write(self, path: Path):
        header = [
            "stamp_ns", "number", "status", "used_in_pose", "filtered", "alpha", "lag_px",
            "raw_x0", "raw_y0", "raw_x1", "raw_y1", "raw_x2", "raw_y2", "raw_x3", "raw_y3",
            "used_x0", "used_y0", "used_x1", "used_y1", "used_x2", "used_y2",
            "used_x3", "used_y3",
        ]
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(header)
            writer.writerows(self.rows)
        return header

    def summary(self):
        frames = len({row[0] for row in self.rows})
        filtered = sum(1 for row in self.rows if row[4])
        used = sum(1 for row in self.rows if row[3])
        alphas = [row[5] for row in self.rows if row[4]]
        lags = [row[6] for row in self.rows if row[4]]
        return {
            "rows": len(self.rows),
            "frames": frames,
            "filtered_rows": filtered,
            "used_rows": used,
            "dropped": self.dropped,
            "alpha_mean": (sum(alphas) / len(alphas)) if alphas else None,
            "lag_px_mean": (sum(lags) / len(lags)) if lags else None,
        }


def default_output() -> Path:
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    return REPO_ROOT / "log" / f"stabilization_{stamp}.csv"


def main() -> int:
    parser = argparse.ArgumentParser(description="记录角点稳定化逐帧数据")
    parser.add_argument("--seconds", type=float, default=10.0)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--max-rows", type=int, default=500000)
    args = parser.parse_args()
    if DebugStabilization is None:
        print("当前安装缺少 DebugStabilization 消息；请先编译 rm_interfaces。", file=sys.stderr)
        return 2
    if not math.isfinite(args.seconds) or args.seconds <= 0:
        print("--seconds 必须是正有限数", file=sys.stderr)
        return 2

    rclpy.init()
    node = Recorder(args.max_rows)
    try:
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline and rclpy.ok():
            rclpy.spin_once(node, timeout_sec=0.1)
        output = args.output or default_output()
        output.parent.mkdir(parents=True, exist_ok=True)
        node.write(output)
        summary = node.summary()
        print(f"已保存 {output}")
        print(
            "rows={rows} frames={frames} filtered={filtered_rows} used={used_rows} "
            "alpha_mean={alpha_mean} lag_px_mean={lag_px_mean} dropped={dropped}".format(**summary)
        )
        if summary["rows"] == 0:
            print("没有收到稳定化诊断数据：检查 debug 是否开启、检测是否有输出。", file=sys.stderr)
            return 1
        return 0
    except KeyboardInterrupt:
        return 130
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    sys.exit(main())

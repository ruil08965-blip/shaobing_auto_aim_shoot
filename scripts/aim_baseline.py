#!/usr/bin/env python3
"""只读自瞄基线采集：按原图时间戳统计 PnP、跟踪、指令与阶段耗时。

用于稳定化改造前后的对照（阶段0 建立方法，改造后做 A/B）。只订阅话题，
不发布、不解码图像、不访问 TF，不进入检测/解算回调节奏之外的路径。

指标口径（均写入 summary.json，字段带含义注释）：
- detector.armors_per_frame / single_target_*: 装甲板消息条数、视线角与距离；
  视线角由相机光学系位姿位置计算（yaw=atan2(x,z)、pitch=atan2(y,|x,z|)），
  只作帧间相对比较，不是板面欧拉角，也不是真值。
- detector.frame_to_frame_*: 相邻图像时间戳之间的一阶差分，同时包含真实运动
  与抖动，必须结合场景（静止/慢转/快转）解读。
- solver.cmd_*: 云台指令 yaw/pitch 与首差（yaw 首差按 ±180 环绕归一）。
- solver.command_age_ms: 收到指令时距目标测量时间戳的毫秒数（header 为测量
  时间，不是发送时间；跨进程时钟未同步时不等于端到端延迟）。
- tracker.*: 解算侧诊断原因、匹配/预测比例与残差。
- timing.*: 最近一个约 2 秒窗口的 P50/P95/均值（来自现有 PipelineTiming）。

用法:
  python3 scripts/aim_baseline.py --seconds 12
  python3 scripts/aim_baseline.py --seconds 12 --write-samples
  python3 scripts/aim_baseline.py --check
"""

import argparse
import json
import math
import sys
import time
from collections import Counter, deque
from datetime import datetime
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]

import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data

from rm_interfaces.msg import Armors, GimbalCmd, Target

try:
    from rm_interfaces.msg import TrackerDiagnostics
except ImportError:  # 旧安装缺少诊断消息时降级
    TrackerDiagnostics = None

try:
    from rm_interfaces.msg import PipelineTiming
except ImportError:
    PipelineTiming = None

MAX_SAMPLES = 20000

TIMING_TOPICS = (
    "/armor_detector/timing",
    "/camera_driver/timing",
    "/armor_solver/timing",
)


def stamp_ns(header) -> int:
    return int(header.stamp.sec) * 1_000_000_000 + int(header.stamp.nanosec)


def wrap_deg(value: float) -> float:
    """把角度差归一化到 (-180, 180]，避免 ±180 交界被当成整圈转动。"""
    return (value + 180.0) % 360.0 - 180.0


def percentile(values, q: float):
    if not values:
        return None
    ordered = sorted(values)
    if len(ordered) == 1:
        return float(ordered[0])
    index = min(len(ordered) - 1, max(0, int(round((len(ordered) - 1) * q))))
    return float(ordered[index])


def summarize(values):
    """有界数值摘要；空输入返回 None，避免把缺失当成 0。"""
    values = [v for v in values if isinstance(v, (int, float)) and math.isfinite(v)]
    if not values:
        return None
    count = len(values)
    mean = sum(values) / count
    variance = sum((v - mean) ** 2 for v in values) / count
    return {
        "n": count,
        "mean": mean,
        "std": math.sqrt(max(variance, 0.0)),
        "p50": percentile(values, 0.50),
        "p95": percentile(values, 0.95),
        "max": max(values),
        "min": min(values),
    }


def timing_payload(msg):
    labels = list(getattr(msg, "labels", []))
    arrays = {
        name: list(getattr(msg, name, [])) for name in ("mean_ms", "p95_ms", "max_ms")
    }
    metrics = []
    for index, label in enumerate(labels):
        row = {"label": label}
        for name, values in arrays.items():
            value = values[index] if index < len(values) else None
            row[name] = value if isinstance(value, (int, float)) and math.isfinite(value) else None
        metrics.append(row)
    return {
        "stage": int(getattr(msg, "stage", 0)),
        "sample_count": int(getattr(msg, "sample_count", 0)),
        "window_seconds": getattr(msg, "window_seconds", None),
        "metrics": metrics,
    }


class BaslineCollector(Node):
    """只读收集器。所有回调只做有界追加，不写盘、不阻塞。"""

    def __init__(self):
        super().__init__("aim_baseline")
        self.armor_frames = []  # (stamp_ns, [(number, pos, quat)])
        self.targets = deque(maxlen=MAX_SAMPLES)
        self.commands = deque(maxlen=MAX_SAMPLES)
        self.diagnostics = deque(maxlen=MAX_SAMPLES)
        self.timings = {}
        self.publisher_seen = Counter()

        self.create_subscription(
            Armors, "/armor_detector/armors", self.on_armors, qos_profile_sensor_data
        )
        self.create_subscription(
            Target, "/armor_solver/target", self.on_target, qos_profile_sensor_data
        )
        self.create_subscription(
            GimbalCmd, "/armor_solver/cmd_gimbal", self.on_command, qos_profile_sensor_data
        )
        if TrackerDiagnostics is not None:
            self.create_subscription(
                TrackerDiagnostics,
                "/armor_solver/debug_tracking",
                self.on_diagnostic,
                qos_profile_sensor_data,
            )
        if PipelineTiming is not None:
            for topic in TIMING_TOPICS:
                self.create_subscription(
                    PipelineTiming,
                    topic,
                    lambda msg, name=topic: self.on_timing(name, msg),
                    qos_profile_sensor_data,
                )

    # ---- 回调 ------------------------------------------------------------
    def on_armors(self, msg):
        self.publisher_seen["/armor_detector/armors"] += 1
        armors = []
        for armor in msg.armors:
            position = armor.pose.position
            quat = armor.pose.orientation
            armors.append(
                {
                    "number": str(armor.number),
                    "type": str(armor.type),
                    "x": float(position.x),
                    "y": float(position.y),
                    "z": float(position.z),
                    "qx": float(quat.x),
                    "qy": float(quat.y),
                    "qz": float(quat.z),
                    "qw": float(quat.w),
                }
            )
        self.armor_frames.append((stamp_ns(msg.header), armors))

    def on_target(self, msg):
        self.publisher_seen["/armor_solver/target"] += 1
        self.targets.append(
            {
                "stamp": stamp_ns(msg.header),
                "tracking": bool(msg.tracking),
                "x": float(msg.position.x),
                "y": float(msg.position.y),
                "z": float(msg.position.z),
                "vx": float(msg.velocity.x),
                "vy": float(msg.velocity.y),
                "vz": float(msg.velocity.z),
                "yaw": float(msg.yaw),
                "v_yaw": float(msg.v_yaw),
            }
        )

    def on_command(self, msg):
        self.publisher_seen["/armor_solver/cmd_gimbal"] += 1
        now_ns = self.get_clock().now().nanoseconds
        self.commands.append(
            {
                "stamp": stamp_ns(msg.header),
                "age_ms": (now_ns - stamp_ns(msg.header)) / 1e6,
                "yaw": float(msg.yaw),
                "pitch": float(msg.pitch),
                "yaw_diff": float(msg.yaw_diff),
                "pitch_diff": float(msg.pitch_diff),
                "distance": float(msg.distance),
                "fire": bool(msg.fire_advice),
            }
        )

    def on_diagnostic(self, msg):
        self.publisher_seen["/armor_solver/debug_tracking"] += 1
        self.diagnostics.append(
            {
                "reason": int(msg.reason),
                "state": int(msg.state),
                "matched": bool(msg.measurement_matched),
                "resumed": bool(msg.resumed),
                "prediction_only": bool(msg.prediction_only),
                "position_residual": float(msg.position_residual),
                "yaw_residual": float(msg.yaw_residual),
            }
        )

    def on_timing(self, topic: str, msg):
        self.publisher_seen[topic] += 1
        self.timings[topic] = timing_payload(msg)

    # ---- 汇总 ------------------------------------------------------------
    def summary(self, seconds: float, samples: bool):
        frames = sorted(self.armor_frames, key=lambda item: item[0])
        frames_with_armors = sum(1 for _, armors in frames if armors)
        single_target = [
            (stamp, armors[0]) for stamp, armors in frames if len(armors) == 1
        ]
        sight_yaw, sight_pitch, sight_distance = [], [], []
        for _, armor in single_target:
            x, y, z = armor["x"], armor["y"], armor["z"]
            planar = math.hypot(x, z)
            if z <= 1e-6 or not all(math.isfinite(v) for v in (x, y, z)):
                continue
            sight_yaw.append(math.degrees(math.atan2(x, z)))
            sight_pitch.append(math.degrees(math.atan2(y, planar)))
            sight_distance.append(math.sqrt(x * x + y * y + z * z))

        def frame_deltas(series):
            deltas = []
            for previous, current in zip(series, series[1:]):
                deltas.append(abs(current - previous))
            return deltas

        target_rows = [row for row in self.targets]
        tracking_rows = [row for row in target_rows if row["tracking"]]
        command_rows = [row for row in self.commands]
        cmd_yaw_series = [row["yaw"] for row in command_rows]
        cmd_pitch_series = [row["pitch"] for row in command_rows]
        cmd_yaw_deltas = []
        for previous, current in zip(cmd_yaw_series, cmd_yaw_series[1:]):
            cmd_yaw_deltas.append(abs(wrap_deg(current - previous)))
        target_xy_deltas = []
        for previous, current in zip(tracking_rows, tracking_rows[1:]):
            target_xy_deltas.append(
                math.hypot(current["x"] - previous["x"], current["y"] - previous["y"])
            )

        diagnostic_rows = [row for row in self.diagnostics]
        reasons = Counter(row["reason"] for row in diagnostic_rows)
        summaries = {
            "generated_at": datetime.now().isoformat(timespec="seconds"),
            "duration_seconds": seconds,
            "topics_seen": dict(self.publisher_seen),
            "detector": {
                "frames_received": len(frames),
                "frames_with_armors": frames_with_armors,
                "armor_ratio": (frames_with_armors / len(frames)) if frames else None,
                "armors_per_frame": summarize([len(a) for _, a in frames]),
                "single_target_frames": len(single_target),
                "sight_yaw_deg": summarize(sight_yaw),
                "sight_pitch_deg": summarize(sight_pitch),
                "sight_distance_m": summarize(sight_distance),
                "frame_to_frame_yaw_deg": summarize(frame_deltas(sight_yaw)),
                "frame_to_frame_pitch_deg": summarize(frame_deltas(sight_pitch)),
                "frame_to_frame_distance_m": summarize(frame_deltas(sight_distance)),
            },
            "solver": {
                "target_messages": len(target_rows),
                "tracking_ratio": (
                    len(tracking_rows) / len(target_rows) if target_rows else None
                ),
                "target_position_m": summarize(
                    [math.hypot(r["x"], r["y"]) for r in tracking_rows]
                ),
                "target_v_yaw_deg_s": summarize(
                    [math.degrees(r["v_yaw"]) for r in tracking_rows]
                ),
                "target_xy_step_m": summarize(target_xy_deltas),
                "command_messages": len(command_rows),
                "fire_ratio": (
                    sum(1 for r in command_rows if r["fire"]) / len(command_rows)
                    if command_rows
                    else None
                ),
                "no_target_ratio": (
                    sum(1 for r in command_rows if r["distance"] < 0) / len(command_rows)
                    if command_rows
                    else None
                ),
                "cmd_yaw_deg": summarize(cmd_yaw_series),
                "cmd_pitch_deg": summarize(cmd_pitch_series),
                "cmd_frame_to_frame_yaw_deg": summarize(cmd_yaw_deltas),
                "cmd_frame_to_frame_pitch_deg": summarize(
                    frame_deltas(cmd_pitch_series)
                ),
                "command_age_ms": summarize([r["age_ms"] for r in command_rows]),
                "tracker": {
                    "samples": len(diagnostic_rows),
                    "reason_counts": {str(k): v for k, v in sorted(reasons.items())},
                    "matched_ratio": (
                        sum(1 for r in diagnostic_rows if r["matched"])
                        / len(diagnostic_rows)
                        if diagnostic_rows
                        else None
                    ),
                    "prediction_only_ratio": (
                        sum(1 for r in diagnostic_rows if r["prediction_only"])
                        / len(diagnostic_rows)
                        if diagnostic_rows
                        else None
                    ),
                    "position_residual_m": summarize(
                        [r["position_residual"] for r in diagnostic_rows
                         if r["position_residual"] >= 0]
                    ),
                    "yaw_residual_rad": summarize(
                        [r["yaw_residual"] for r in diagnostic_rows
                         if r["yaw_residual"] >= 0]
                    ),
                },
            },
            "timing": self.timings,
            "notes": [
                "视线角由相机光学系位姿位置计算，仅用于帧间相对比较。",
                "帧间一阶差分同时包含真实运动与抖动，需按场景（静止/慢转/快转）解读。",
                "command_age_ms 使用接收时刻与本机时钟，跨进程未同步时不是端到端延迟。",
                "本脚本只读，不发布、不解码图像、不访问 TF。",
            ],
            "samples": None,
        }
        if samples:
            summaries["samples"] = {
                "armors": frames[-500:],
                "targets": list(self.targets)[-500:],
                "commands": list(self.commands)[-500:],
                "diagnostics": list(self.diagnostics)[-500:],
            }
        return summaries


def check_topics(node: BaslineCollector, timeout_seconds: float = 5.0) -> int:
    deadline = time.monotonic() + timeout_seconds
    while time.monotonic() < deadline:
        rclpy.spin_once(node, timeout_sec=0.1)
    seen = node.publisher_seen
    required = {
        "/armor_detector/armors": "检测输出",
        "/armor_solver/cmd_gimbal": "云台指令",
    }
    missing = [name for name in required if seen.get(name, 0) == 0]
    print("基线所需话题：")
    for topic in required:
        count = seen.get(topic, 0)
        print(f"  {topic}: {'有数据' if count else '无数据'}（{count} 条）")
    optional = [
        "/armor_solver/target",
        "/armor_solver/debug_tracking",
        "/armor_detector/timing",
        "/camera_driver/timing",
        "/armor_solver/timing",
    ]
    for topic in optional:
        count = seen.get(topic, 0)
        print(f"  {topic}: {'有数据' if count else '未采集到'}（{count} 条）")
    if missing:
        print("缺少必需话题数据：先按 read.md 启动整套自瞄并确认识别有输出。", file=sys.stderr)
        return 1
    return 0


def default_output_dir() -> Path:
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    return REPO_ROOT / "log" / f"aim_baseline_{stamp}"


def main() -> int:
    parser = argparse.ArgumentParser(description="只读自瞄基线采集")
    parser.add_argument("--seconds", type=float, default=12.0, help="采集时长，默认 12 秒")
    parser.add_argument("--out", type=Path, help="输出目录；缺省 log/aim_baseline_<时间>")
    parser.add_argument("--write-samples", action="store_true", help="额外保存最近样本")
    parser.add_argument("--check", action="store_true", help="只检查话题是否有数据")
    args = parser.parse_args()

    if not math.isfinite(args.seconds) or args.seconds <= 0:
        print("--seconds 必须是正有限数", file=sys.stderr)
        return 2
    rclpy.init()
    node = BaslineCollector()
    try:
        if args.check:
            return check_topics(node)
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline and rclpy.ok():
            rclpy.spin_once(node, timeout_sec=0.1)
        summary = node.summary(args.seconds, args.write_samples)
        output = args.out or default_output_dir()
        output.mkdir(parents=True, exist_ok=True)
        path = output / "summary.json"
        path.write_text(
            json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        print(json.dumps(summary, ensure_ascii=False, indent=2))
        print(f"已保存：{path}")
        return 0
    except KeyboardInterrupt:
        return 130
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    sys.exit(main())

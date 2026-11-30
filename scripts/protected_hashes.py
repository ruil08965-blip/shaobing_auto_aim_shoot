#!/usr/bin/env python3
"""识别链保护文件哈希生成/校验。

自瞄稳定化改造期间，识别链（颜色分割、连通域、旋转外接矩形四点、LeNet、
轮廓过滤、二维选择、PnP 及模型/标定）必须保持逐字节不变。本脚本生成或校验
这些文件的 sha256 清单，供每个阶段留档和回归检查。

用法:
  python3 scripts/protected_hashes.py generate --output protected-sha256.json
  python3 scripts/protected_hashes.py verify --file protected-sha256.json

退出码: 0 全部一致/生成成功; 1 存在缺失或不一致; 2 参数/环境错误。
"""

import argparse
import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]

# 识别链、模型、标定与上游固定依赖：稳定化改造不得改动这些文件。
PROTECTED_FILES = [
    # 检测与分类核心
    "JF_vision/rm_auto_aim/armor_detector/src/armor_detector.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/number_classifier.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/single_target_selector.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/multi_target_selector.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/armor_pose_estimator.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/ba_solver.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/graph_optimizer.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/angle_rescue.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/digit_template_matcher.cpp",
    "JF_vision/rm_auto_aim/armor_detector/src/digit_tracker.cpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/armor_detector.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/number_classifier.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/single_target_selector.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/multi_target_selector.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/armor_pose_estimator.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/ba_solver.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/graph_optimizer.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/digit_template_matcher.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/digit_tracker.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/preview_image.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/types.hpp",
    "JF_vision/rm_auto_aim/armor_detector/include/armor_detector/target_geometry.hpp",
    # 模型与标签
    "JF_vision/rm_auto_aim/armor_detector/model/lenet_led.onnx",
    "JF_vision/rm_auto_aim/armor_detector/model/label_led.txt",
    "JF_vision/rm_auto_aim/armor_detector/model/lenet.onnx",
    "JF_vision/rm_auto_aim/armor_detector/model/label.txt",
    # 相机标定与采集参数（识别几何依赖）
    "JF_vision/rm_bringup/config/camera_info.yaml",
    "JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml",
    # 解算运动模型（稳定化不改运动模型）
    "JF_vision/rm_auto_aim/armor_solver/include/armor_solver/motion_model.hpp",
]


def sha256_of(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def build_manifest() -> dict:
    files = {}
    missing = []
    for relative in PROTECTED_FILES:
        path = REPO_ROOT / relative
        if not path.is_file():
            missing.append(relative)
            continue
        files[relative] = sha256_of(path)
    return {
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "repo_root": str(REPO_ROOT),
        "count": len(files),
        "missing": missing,
        "files": files,
    }


def verify_manifest(manifest: dict) -> int:
    expected = manifest.get("files", {})
    problems = []
    missing = []
    for relative, digest in expected.items():
        path = REPO_ROOT / relative
        if not path.is_file():
            missing.append(relative)
            continue
        actual = sha256_of(path)
        if actual != digest:
            problems.append((relative, digest, actual))
    unlisted = [p for p in PROTECTED_FILES if p not in expected]
    if not problems and not missing and not unlisted:
        print(f"识别链保护文件校验通过：{len(expected)} 个文件全部一致。")
        return 0
    if missing:
        print("缺失文件：")
        for item in missing:
            print(f"  - {item}")
    if problems:
        print("哈希不一致：")
        for relative, before, after in problems:
            print(f"  - {relative}")
            print(f"      记录: {before}")
            print(f"      现在: {after}")
    if unlisted:
        print("清单未覆盖的保护文件（请用当前脚本重新生成）：")
        for item in unlisted:
            print(f"  - {item}")
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(description="识别链保护文件哈希生成/校验")
    sub = parser.add_subparsers(dest="command", required=True)
    generate = sub.add_parser("generate", help="生成当前工作树的哈希清单")
    generate.add_argument("--output", type=Path, help="写入 JSON 文件；缺省打印到标准输出")
    check = sub.add_parser("verify", help="按清单校验当前工作树")
    check.add_argument("--file", type=Path, required=True, help="此前生成的 JSON 清单")
    args = parser.parse_args()

    if args.command == "generate":
        manifest = build_manifest()
        if manifest["missing"]:
            print("警告：以下保护文件在当前工作树中缺失：", file=sys.stderr)
            for item in manifest["missing"]:
                print(f"  - {item}", file=sys.stderr)
        text = json.dumps(manifest, ensure_ascii=False, indent=2) + "\n"
        if args.output:
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_text(text, encoding="utf-8")
            print(f"已生成 {args.output}（{manifest['count']} 个文件）")
        else:
            print(text, end="")
        return 0

    if not args.file.is_file():
        print(f"找不到清单文件：{args.file}", file=sys.stderr)
        return 2
    try:
        manifest = json.loads(args.file.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        print(f"无法读取清单文件：{error}", file=sys.stderr)
        return 2
    return verify_manifest(manifest)


if __name__ == "__main__":
    sys.exit(main())

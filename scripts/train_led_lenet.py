#!/usr/bin/env python3
"""Fine-tune the existing LeNet on curated LED masks; export OpenCV-compatible ONNX.

Training-only dependencies live in a separate venv. ROS does not import PyTorch.
Inputs follow NumberClassifier: upright 20x28 glyph plus 4px black side padding.
"""

import argparse
import copy
import hashlib
import json
from pathlib import Path
import time

import cv2
import numpy as np
import onnx
from onnx import numpy_helper
import torch
from torch import nn
from torch.nn import functional as F

LEGACY_LABELS = ["1", "2", "3", "4", "5", "outpost", "sentry", "base", "negative"]
# Append 7: preserve all legacy output indices and keep the original model/labels paired.
LABELS = LEGACY_LABELS + ["7"]
TARGET_LABELS = ["1", "3", "7"]
TARGET_INDICES = [LABELS.index(label) for label in TARGET_LABELS]
NEGATIVE_INDEX = LABELS.index("negative")
POSITIVE_SAMPLES_PER_CLASS = 2400


def positive_masks(dataset, split):
    manifest_path = dataset / "labels.json"
    # Old curated datasets contain only 3. New mixed datasets name every mask.
    manifest = json.loads(manifest_path.read_text()) if manifest_path.exists() else None
    groups = {}
    for path in sorted((dataset / split).glob("*.png")):
        key = path.relative_to(dataset).as_posix()
        label = "3" if manifest is None else manifest.get(key)
        if label not in TARGET_LABELS:
            raise ValueError(f"Missing or unsupported positive label for {key}: {label}")
        mask = cv2.imread(str(path), 0)
        if mask is None or mask.shape != (28, 28) or not np.any(mask):
            raise ValueError(f"Invalid 28x28 positive mask: {path}")
        groups.setdefault(LABELS.index(label), []).append((path, mask))
    return groups


class LeNet(nn.Module):
    def __init__(self, num_classes=len(LABELS)):
        super().__init__()
        self.conv1 = nn.Conv2d(1, 6, 5, padding=2, bias=False)
        self.conv2 = nn.Conv2d(6, 16, 5, bias=False)
        self.fc1 = nn.Linear(400, 120)
        self.fc2 = nn.Linear(120, 84)
        self.fc3 = nn.Linear(84, num_classes)

    def logits(self, x):
        x = F.max_pool2d(F.relu(self.conv1(x)), 2)
        x = F.max_pool2d(F.relu(self.conv2(x)), 2)
        x = torch.flatten(x, 1)
        return self.fc3(F.relu(self.fc2(F.relu(self.fc1(x)))))

    def forward(self, x):
        return F.softmax(self.logits(x), dim=1)


def load_original(path):
    weights = {
        item.name: torch.from_numpy(numpy_helper.to_array(item).copy())
        for item in onnx.load(str(path)).graph.initializer
    }
    count = weights["fc3.bias"].numel()
    if count not in {len(LEGACY_LABELS), len(LABELS)}:
        raise ValueError(f"Unsupported LeNet output count: {count}")
    model = LeNet(count)
    model.load_state_dict(weights, strict=True)
    model.eval()
    return model


def expand_output(model):
    """Retain every old class's logits when adding the new class."""
    if model.fc3.out_features == len(LABELS):
        return model
    previous = model.fc3
    model.fc3 = nn.Linear(previous.in_features, len(LABELS))
    with torch.no_grad():
        model.fc3.weight[:previous.out_features].copy_(previous.weight)
        model.fc3.bias[:previous.out_features].copy_(previous.bias)
        model.fc3.weight[previous.out_features:].zero_()
        model.fc3.bias[previous.out_features:].fill_(-4)
    return model


def runtime_choice(prediction, names=LABELS):
    # Runtime takes each row's argmax, rejects base/background, then chooses a row.
    winners = prediction.argmax(1)
    rows = [row for row, index in enumerate(winners) if names[index] not in {"base", "negative"}]
    if not rows:
        return -1, names.index("negative"), 0.0
    row = max(rows, key=lambda row: prediction[row, winners[row]])
    return row, int(winners[row]), float(prediction[row, winners[row]])


def normalize(mask):
    ys, xs = np.where(mask > 12)
    if not len(xs):
        return np.zeros((28, 28), np.uint8)
    crop = mask[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    crop = cv2.resize(crop, (20, 28), interpolation=cv2.INTER_AREA)
    return cv2.copyMakeBorder(crop, 0, 0, 4, 4, cv2.BORDER_CONSTANT, value=0)


def augment(mask, rng):
    patch = cv2.resize(mask[:, 4:24], (80, 112), interpolation=cv2.INTER_LINEAR)
    thickness = int(rng.integers(-1, 2))
    if thickness:
        kernel = np.ones((3, 3), np.uint8)
        patch = cv2.dilate(patch, kernel) if thickness > 0 else cv2.erode(patch, kernel)
    matrix = cv2.getRotationMatrix2D((40, 56), float(rng.uniform(-10, 10)), 0.82)
    matrix[0, 1] += float(rng.uniform(-0.18, 0.18))
    matrix[1, 0] += float(rng.uniform(-0.10, 0.10))
    patch = cv2.warpAffine(patch, matrix, (104, 136))
    if rng.random() < 0.5:
        # Train on mild projective shape changes without adding an inference
        # search. All four canvas corners stay inside the padded output.
        source = np.float32([[0, 0], [103, 0], [103, 135], [0, 135]])
        target = np.float32([[12, 12], [91, 12], [91, 123], [12, 123]])
        target += rng.uniform(-10, 10, (4, 2)).astype(np.float32)
        patch = cv2.warpPerspective(patch, cv2.getPerspectiveTransform(source, target), (104, 136))
    if rng.random() < 0.35:
        step = int(rng.integers(6, 12))
        patch[int(rng.integers(step))::step] //= 3
    if rng.random() < 0.4:
        patch = cv2.GaussianBlur(patch, (3, 3), float(rng.uniform(0.2, 0.8)))
    return normalize(patch)


def make_dataset(dataset, seed):
    rng = np.random.default_rng(seed)
    groups = positive_masks(dataset, "train")
    positives = [mask for samples in groups.values() for _, mask in samples]
    negatives = [cv2.imread(str(p), 0) for p in sorted((dataset / "negative").glob("*.png"))]
    if not positives or not negatives or any(p is None or p.shape != (28, 28) for p in positives + negatives):
        raise ValueError("Curated train/negative directories must contain 28x28 masks")
    inputs, labels = [], []
    for label, samples in sorted(groups.items()):
        for _ in range(POSITIVE_SAMPLES_PER_CLASS):
            inputs.append(augment(samples[int(rng.integers(len(samples)))][1], rng))
            labels.append(label)
    fonts = [cv2.FONT_HERSHEY_SIMPLEX, cv2.FONT_HERSHEY_DUPLEX, cv2.FONT_HERSHEY_COMPLEX,
             cv2.FONT_HERSHEY_TRIPLEX, cv2.FONT_HERSHEY_PLAIN]
    for _ in range(2200):
        digit = str(rng.choice([0, 1, 2, 4, 5, 6, 7, 8, 9]))
        mask = np.zeros((112, 80), np.uint8)
        font = int(rng.choice(fonts))
        cv2.putText(mask, digit, (3, 90), font, float(rng.uniform(1.9, 2.7)), 255,
                    int(rng.integers(2, 7)), cv2.LINE_AA)
        inputs.append(augment(normalize(mask), rng))
        labels.append(LABELS.index(digit) if digit in {"1", "2", "4", "5", "7"} else NEGATIVE_INDEX)
    for _ in range(2200):
        if rng.random() < 0.5:
            # A strip/half-loop is not a complete digit suitable for four-point
            # pose estimation. Teach the classifier to reject disconnected
            # fragments rather than overconfidently calling every curved blob 3.
            fragment = positives[int(rng.integers(len(positives)))][:, 4:24]
            # Only crop vertically: a narrow left/right projection can still be
            # a genuine complete glyph under strong yaw foreshortening.
            length = int(rng.integers(6, 14))
            begin = int(rng.integers(0, 29 - length))
            fragment = fragment[begin:begin + length]
            inputs.append(augment(normalize(fragment), rng))
        else:
            inputs.append(augment(negatives[int(rng.integers(len(negatives)))], rng))
        labels.append(NEGATIVE_INDEX)
    for _ in range(1000):
        if rng.random() < 0.30:
            # Runtime tries four orientations. Wrong-way copies must not beat
            # the complete upright glyph's score and permute its pose corners.
            source = positives[int(rng.integers(len(positives)))][:, 4:24]
            source = np.rot90(source, int(rng.integers(1, 4))).copy()
            inputs.append(augment(normalize(source), rng))
            labels.append(NEGATIVE_INDEX)
            continue
        mask = np.zeros((84, 60), np.uint8)
        for _ in range(int(rng.integers(1, 7))):
            a = tuple(int(v) for v in rng.integers([0, 0], [60, 84]))
            b = tuple(int(v) for v in rng.integers([0, 0], [60, 84]))
            cv2.line(mask, a, b, 255, int(rng.integers(2, 10)))
        inputs.append(normalize(mask))
        labels.append(NEGATIVE_INDEX)
    return np.stack(inputs).astype(np.float32)[:, None] / 255, np.array(labels), rng


def main():
    repo = Path(__file__).resolve().parents[1]
    model_dir = repo / "JF_vision/rm_auto_aim/armor_detector/model"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dataset", type=Path, default=model_dir / "led_training")
    parser.add_argument("--base-model", type=Path, default=model_dir / "lenet.onnx")
    parser.add_argument("--output", type=Path, default=model_dir / "lenet_led.onnx")
    parser.add_argument("--report", type=Path, default=model_dir / "led_training_report.json")
    parser.add_argument("--steps", type=int, default=700)
    parser.add_argument("--seed", type=int, default=20261124)
    args = parser.parse_args()
    if args.steps < 1 or args.output.resolve() == args.base_model.resolve():
        parser.error("Use positive training steps and keep the original ONNX separately")
    torch.set_num_threads(2)
    cv2.setNumThreads(1)
    torch.manual_seed(args.seed)
    inputs, labels, rng = make_dataset(args.dataset, args.seed)
    real_groups = positive_masks(args.dataset, "train")
    validation_groups = positive_masks(args.dataset, "validation")
    if not real_groups.keys() <= validation_groups.keys():
        raise ValueError("Every trained real digit needs a separate held-out photo mask")
    positive_count = POSITIVE_SAMPLES_PER_CLASS * len(real_groups)
    model = load_original(args.base_model)
    old_labels = LABELS[:model.fc3.out_features]
    teacher = copy.deepcopy(model)
    with torch.no_grad():
        original = teacher(torch.from_numpy(inputs[:32])).numpy()
    cv_net = cv2.dnn.readNetFromONNX(str(args.base_model))
    cv_net.setInput(inputs[:32])
    parity = float(np.abs(original - cv_net.forward().reshape(32, len(old_labels))).max())
    if parity > 1e-4:
        raise RuntimeError(f"Original ONNX/PyTorch conversion mismatch: {parity}")
    model = expand_output(model)
    # Retain the base model's other outputs while learning all LED digits.
    with torch.no_grad():
        replay = teacher(torch.from_numpy(inputs[positive_count:])).detach()
        replay = F.pad(replay, (0, len(LABELS) - len(old_labels)))
        # The old model knew no 7; do not distill its rejection of newly labeled 7s.
        new_sevens = torch.from_numpy(labels[positive_count:] == LABELS.index("7"))
        replay[new_sevens] = 0
        replay[new_sevens, LABELS.index("7")] = 1
    optimizer = torch.optim.Adam(model.parameters(), lr=2e-4, weight_decay=1e-4)
    anchor = {name: value.detach().clone() for name, value in model.named_parameters()}
    start = time.perf_counter()
    model.train()
    for step in range(args.steps):
        ix = rng.integers(0, len(inputs), size=96)
        x = torch.from_numpy(inputs[ix])
        y = torch.from_numpy(labels[ix]).long()
        loss = F.cross_entropy(model.logits(x), y)
        replay_ix = rng.integers(0, len(replay), size=32)
        replay_x = torch.from_numpy(inputs[positive_count + replay_ix])
        target = replay[replay_ix]
        loss += 0.10 * F.kl_div(F.log_softmax(model.logits(replay_x), dim=1), target,
                              reduction="batchmean")
        loss += 0.005 * sum((p - anchor[n]).square().mean() for n, p in model.named_parameters())
        optimizer.zero_grad(set_to_none=True)
        loss.backward()
        optimizer.step()
        if (step + 1) % 100 == 0:
            print(f"step={step+1} loss={float(loss):.4f}", flush=True)
    model.eval()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    temporary = args.output.with_suffix(".pending.onnx")
    torch.onnx.export(model, torch.zeros(1, 1, 28, 28), str(temporary), opset_version=11,
                      input_names=["input"], output_names=["probabilities"],
                      dynamic_axes={"input": {0: "batch"}, "probabilities": {0: "batch"}},
                      do_constant_folding=True)
    onnx.checker.check_model(onnx.load(str(temporary)))
    net = cv2.dnn.readNetFromONNX(str(temporary))
    parity_by_batch = {}
    for count in [1, 4, 8, 12, 16]:
        sample = inputs[:count]
        net.setInput(sample)
        actual = net.forward().reshape(count, len(LABELS))
        with torch.no_grad():
            expected = model(torch.from_numpy(sample)).numpy()
        error = float(np.abs(actual - expected).max())
        if error > 1e-4 or not np.isfinite(actual).all():
            raise RuntimeError(f"ONNX export failed for batch {count}: {error}")
        parity_by_batch[str(count)] = error
    scores = []
    for label, samples in sorted(validation_groups.items()):
        for path, mask in samples:
            views = [mask] + [normalize(np.rot90(mask[:, 4:24], turns).copy()) for turns in range(1, 4)]
            blob = np.stack(views).astype(np.float32)[:, None] / 255
            net.setInput(blob)
            prediction = net.forward().reshape(4, len(LABELS))
            cv_net.setInput(blob)
            before = cv_net.forward().reshape(4, len(old_labels))
            # Match NumberClassifier: choose the best non-background label
            # across the four current-frame crops, then apply the whitelist.
            turns, chosen, probability = runtime_choice(prediction)
            scores.append({
                "glyph": path.stem, "expected_label": LABELS[label],
                "old_expected_probability": float(before[0, label]) if label < len(old_labels) else None,
                "expected_probability": float(prediction[0, label]),
                "predicted_label_index": int(prediction[0].argmax()),
                "runtime_label": LABELS[chosen], "runtime_quarter_turn": int(turns),
                "runtime_probability": probability,
            })
    # These held-out masks are initial checks, not a reason to tune on their source photos.
    if any(s["expected_probability"] < 0.75 or
           LABELS[s["predicted_label_index"]] != s["expected_label"] or
           s["runtime_label"] != s["expected_label"] or s["runtime_quarter_turn"] != 0
           for s in scores):
        temporary.unlink()
        raise RuntimeError(f"Held-out photo glyphs did not pass deployment threshold: {scores}")
    background_checks = []
    for path in sorted((args.dataset / "validation_negative").glob("*.png")):
        mask = cv2.imread(str(path), 0)
        if mask is None or mask.shape != (28, 28):
            raise ValueError(f"Invalid held-out background mask: {path}")
        views = [normalize(np.rot90(mask[:, 4:24], turns).copy()) for turns in range(4)]
        blob = np.stack(views).astype(np.float32)[:, None] / 255
        net.setInput(blob)
        actual = net.forward().reshape(4, len(LABELS))
        cv_net.setInput(blob)
        before = cv_net.forward().reshape(4, len(old_labels))
        old_targets = [i for i in TARGET_INDICES if i < len(old_labels)]
        background_checks.append({
            "sample": path.name,
            "max_target_probabilities": {LABELS[i]: float(actual[:, i].max()) for i in TARGET_INDICES},
            "old_max_target_probabilities": {LABELS[i]: float(before[:, i].max()) for i in old_targets},
            "false_accept": bool(np.any(np.isin(actual.argmax(1), TARGET_INDICES) & (actual.max(1) >= 0.75))),
            "old_false_accept": bool(np.any(np.isin(before.argmax(1), old_targets) & (before.max(1) >= 0.75)))
        })
    if sum(s["false_accept"] for s in background_checks) > sum(s["old_false_accept"] for s in background_checks):
        temporary.unlink()
        raise RuntimeError(f"Held-out background false accepts regressed: {background_checks}")
    temporary.replace(args.output)
    args.report.write_text(json.dumps({
        "seed": args.seed, "steps": args.steps, "training_samples": len(inputs),
        "training_seconds": time.perf_counter() - start,
        "base_model_sha256": hashlib.sha256(args.base_model.read_bytes()).hexdigest(),
        "model_sha256": hashlib.sha256(args.output.read_bytes()).hexdigest(),
        "architecture": "LeNet: 6/16 conv, 120/84/10 FC, softmax; unchanged 28x28 input",
        "labels": LABELS,
        "trained_led_labels": [LABELS[i] for i in sorted(real_groups)],
        "original_conversion_max_error": parity, "opencv_batch_parity": parity_by_batch,
        "held_out_photo_glyphs": scores,
        "held_out_backgrounds": background_checks,
        "curated_mask_counts": {name: len(list((args.dataset / name).glob("*.png")))
                                for name in ["train", "validation", "negative", "validation_negative"]},
        "positive_mask_counts_by_label": {
            split: {LABELS[i]: len(samples) for i, samples in groups.items()}
            for split, groups in [("train", real_groups), ("validation", validation_groups)]},
        "dataset_manifest_sha256": hashlib.sha256((args.dataset / "sources.json").read_bytes()).hexdigest(),
        "label_manifest_sha256": hashlib.sha256((args.dataset / "labels.json").read_bytes()).hexdigest()
                                 if (args.dataset / "labels.json").exists() else None,
        "limitation": "Small phone-photo prototype from a single capture session. Neighbouring views remain correlated. Augmentations are not independent real-world samples; camera accuracy and end-to-end latency require live validation."
    }, indent=2) + "\n")
    print(json.dumps({"model": str(args.output), "held_out": scores}, ensure_ascii=False), flush=True)


if __name__ == "__main__":
    main()

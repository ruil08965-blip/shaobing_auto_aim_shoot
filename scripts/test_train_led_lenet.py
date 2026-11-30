#!/usr/bin/env python3
"""Training-only regression checks; run in the isolated LED training venv."""

import json
from pathlib import Path
import tempfile
import unittest

import cv2
import numpy as np
import torch

from train_led_lenet import make_dataset, LeNet, expand_output, runtime_choice, LABELS


class LedDatasetTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        for split in ["train", "negative"]:
            (self.root / split).mkdir()
        for label in ["1", "3", "7"]:
            image = np.zeros((28, 28), np.uint8)
            cv2.putText(image, label, (4, 25), cv2.FONT_HERSHEY_SIMPLEX, .9, 255, 2)
            cv2.imwrite(str(self.root / "train" / f"sample_{label}.png"), image)
        cv2.imwrite(str(self.root / "negative/background.png"), np.zeros((28, 28), np.uint8))
        self.labels = {"train/sample_1.png": "1", "train/sample_3.png": "3", "train/sample_7.png": "7"}
        self.write_labels()

    def write_labels(self):
        (self.root / "labels.json").write_text(json.dumps(self.labels))

    def test_each_real_digit_receives_balanced_positive_training(self):
        inputs, labels, _ = make_dataset(self.root, 20261124)
        self.assertEqual(inputs.shape[1:], (1, 28, 28))
        # A 1 mask mislabeled as 3 leaves only a few synthetic 1s, and fails here.
        self.assertGreaterEqual(np.count_nonzero(labels == 0), 2400)
        self.assertGreaterEqual(np.count_nonzero(labels == 2), 2400)
        self.assertGreaterEqual(np.count_nonzero(labels == LABELS.index("7")), 2400)

    def test_unknown_real_digit_label_is_rejected(self):
        self.labels["train/sample_1.png"] = "unrecognized"
        self.write_labels()
        with self.assertRaises(ValueError):
            make_dataset(self.root, 20261124)


class LedOutputTest(unittest.TestCase):
    def test_expansion_preserves_legacy_logits_and_appends_seven(self):
        torch.manual_seed(20261124)
        model = LeNet(9).eval()
        sample = torch.rand(4, 1, 28, 28)
        before = model.logits(sample).detach()
        model = expand_output(model)
        torch.testing.assert_close(model.logits(sample)[:, :9], before)
        self.assertEqual(model.fc3.out_features, 10)
        self.assertEqual(LABELS[8:], ["negative", "7"])

    def test_background_winner_does_not_promote_runner_up_digit(self):
        scores = np.zeros((4, 10), np.float32)
        scores[:, 8] = .8
        scores[0, 9] = .79
        self.assertEqual(runtime_choice(scores)[:2], (-1, 8))
        scores[2, 9] = .95
        self.assertEqual(runtime_choice(scores)[:2], (2, 9))


if __name__ == "__main__":
    unittest.main()

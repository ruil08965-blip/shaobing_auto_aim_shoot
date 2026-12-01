#!/usr/bin/env python3
"""Exercise scalar timing report parsing without ROS or image subscriptions."""
import ast
import json
import math
from pathlib import Path
from types import SimpleNamespace as NS
import unittest

root = Path(__file__).resolve().parents[3]
source = ast.parse((root/'scripts/diagnose_detection.py').read_text())
names = {'TIMING_LABELS', 'timing_snapshot'}
nodes = [node for node in source.body if (
    isinstance(node, ast.FunctionDef) and node.name in names) or (
    isinstance(node, ast.Assign) and any(
        isinstance(target, ast.Name) and target.id in names for target in node.targets))]
env = {'math': math}
exec(compile(ast.Module(body=nodes, type_ignores=[]), '<timing parser>', 'exec'), env)
parse = env['timing_snapshot']


def window(**changes):
    values = dict(header=NS(stamp=NS(sec=10, nanosec=20), frame_id='camera_optical_frame'),
                  stage=2, sample_count=80, window_seconds=2.0,
                  labels=['pnp_ms', 'result_frame_age_ms'],
                  mean_ms=[1.25, 8.0], p95_ms=[1.8, 12.0], max_ms=[2.5, 15.0],
                  replaced_frames=5)
    values.update(changes)
    return NS(**values)


class TimingSnapshot(unittest.TestCase):
    def test_current_window_values_and_timestamp_are_preserved(self):
        result = parse(window())
        self.assertEqual(result['sample_count'], 80)
        self.assertEqual(result['window_seconds'], 2.0)
        self.assertEqual(result['replaced_frames'], 5)
        self.assertEqual(result['stamp'], {'sec': 10, 'nanosec': 20})
        self.assertEqual(result['metrics'][0],
                         {'label': 'pnp_ms', 'label_zh': 'PnP', 'mean_ms': 1.25,
                          'p95_ms': 1.8, 'max_ms': 2.5})
        self.assertEqual(result['errors'], [])

    def test_unknown_timing_label_is_retained(self):
        result = parse(window(labels=['future_stage'], mean_ms=[0.0], p95_ms=[1.0], max_ms=[2.0]))
        self.assertEqual(result['metrics'][0]['label_zh'], 'future_stage')
        self.assertEqual(result['metrics'][0]['mean_ms'], 0.0)
        self.assertFalse(result['errors'])

    def test_truncated_arrays_report_missing_value_without_crashing(self):
        result = parse(window(p95_ms=[1.8]))
        self.assertIsNone(result['metrics'][1]['p95_ms'])
        self.assertEqual(result['metrics'][1]['mean_ms'], 8.0)
        self.assertTrue(result['errors'])

    def test_nonfinite_and_negative_metrics_do_not_leak_invalid_json(self):
        result = parse(window(mean_ms=[float('nan'), -1.0],
                              max_ms=[float('inf'), 15.0], window_seconds=float('nan')))
        self.assertIsNone(result['window_seconds'])
        self.assertIsNone(result['metrics'][0]['mean_ms'])
        self.assertIsNone(result['metrics'][0]['max_ms'])
        self.assertIsNone(result['metrics'][1]['mean_ms'])
        json.dumps(result, allow_nan=False)
        self.assertTrue(result['errors'])

    def test_empty_window_is_not_fabricated_as_zero_timing(self):
        result = parse(window(sample_count=0, labels=[], mean_ms=[], p95_ms=[], max_ms=[]))
        self.assertEqual(result['metrics'], [])
        self.assertEqual(result['sample_count'], 0)
        self.assertFalse(result['errors'])


if __name__ == '__main__':
    unittest.main()

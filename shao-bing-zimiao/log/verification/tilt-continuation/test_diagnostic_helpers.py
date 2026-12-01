#!/usr/bin/env python3
"""Scalar continuation diagnostics: counts, compatibility, margins and PnP separation."""
import ast
from collections import Counter, OrderedDict
import json
import math
from pathlib import Path
from types import SimpleNamespace as NS
import unittest


root = Path(__file__).resolve().parents[3]
source = ast.parse((root / 'scripts/diagnose_detection.py').read_text())
names = {'ASSOCIATION_REJECTION_LABELS', 'ContinuationDiagnostics', 'REJECTION_REASONS',
         'TRACKER_REASONS', 'PAIR_LABELS', 'frame_stage', 'TrackingPairs'}
nodes = [node for node in source.body if (
    isinstance(node, (ast.FunctionDef, ast.ClassDef)) and node.name in names) or (
    isinstance(node, ast.Assign) and any(
        isinstance(target, ast.Name) and target.id in names for target in node.targets))]
env = {'Counter': Counter, 'OrderedDict': OrderedDict, 'math': math}
exec(compile(ast.Module(body=nodes, type_ignores=[]), '<diagnostic helpers>', 'exec'), env)


def digit(**changes):
    values = dict(number='3', confidence=0.82, accepted=True, rejection_reason=0,
                  classification_margin=0.30, continuation_only=True)
    values.update(changes)
    return NS(**values)


def front(**changes):
    values = dict(header=NS(stamp=NS(sec=1, nanosec=4), frame_id='camera_optical'),
                  foreground_components=4, data=[digit()], classified_candidates=3,
                  filtered_candidates=3, selected_candidates=2, pose_outputs=0,
                  pose_available=True, selection_status=1, continuation_candidates=2,
                  selection_weak_outputs=1, selection_rejected_confidence=1,
                  selection_rejected_identity=2, selection_rejected_scale=3,
                  selection_rejected_position=4, selection_rejected_rotation=5,
                  selection_rejected_shape=6)
    values.update(changes)
    return NS(**values)


class ContinuationReports(unittest.TestCase):
    def diagnostics(self):
        helper = env.get('ContinuationDiagnostics')
        self.assertIsNotNone(helper, 'continuation diagnostic aggregation is missing')
        return helper()

    def test_weak_candidates_and_real_outputs_are_separate_totals(self):
        stats = self.diagnostics()
        stats.add(front())
        stats.add(front(continuation_candidates=3, selection_weak_outputs=0))
        report = stats.report()
        self.assertEqual(report['totals']['continuation_candidates'], 5)
        self.assertEqual(report['totals']['selection_weak_outputs'], 1)
        self.assertEqual(report['field_frames']['continuation_candidates'], 2)

    def test_rejections_sum_pairs_without_capping_to_candidate_or_frame_count(self):
        stats = self.diagnostics()
        stats.add(front())
        stats.add(front(selection_rejected_position=7))
        report = stats.report()
        self.assertEqual(report['association_rejection_pairs'],
                         {'confidence': 2, 'identity': 4, 'scale': 6,
                          'position': 11, 'rotation': 10, 'shape': 12})
        self.assertIn('轨迹', report['note'])
        self.assertIn('候选', report['note'])
        self.assertIn('漏检率', report['note'])

    def test_legacy_messages_do_not_fabricate_zero_measurements(self):
        stats = self.diagnostics()
        stats.add(NS(data=[NS(number='3', confidence=0.9, accepted=True)]))
        report = stats.report()
        self.assertEqual(report['totals'], {})
        self.assertEqual(report['association_rejection_pairs'], {})
        self.assertEqual(report['field_frames'], {})
        self.assertEqual(report['classification_margin_ranges'], {})

    def test_mixed_versions_report_each_field_coverage(self):
        stats = self.diagnostics()
        stats.add(front())
        stats.add(NS(data=[], continuation_candidates=0))
        report = stats.report()
        self.assertEqual(report['field_frames']['continuation_candidates'], 2)
        self.assertEqual(report['field_frames']['selection_weak_outputs'], 1)
        self.assertEqual(report['field_frames']['selection_rejected_rotation'], 1)
        self.assertEqual(report['totals']['selection_weak_outputs'], 1)

    def test_margin_ranges_exclude_background_missing_and_nonfinite_values(self):
        stats = self.diagnostics()
        stats.add(front(data=[digit(classification_margin=0.2),
                              digit(classification_margin=0.7, continuation_only=False),
                              digit(number='negative', classification_margin=0.9),
                              digit(number='base', classification_margin=0.8),
                              digit(number='', classification_margin=0.6),
                              digit(confidence=0.0, classification_margin=0.5),
                              digit(classification_margin=float('nan')),
                              digit(classification_margin=float('inf')),
                              NS(number='3', confidence=0.9, accepted=True)]))
        report = stats.report()
        self.assertEqual(report['classification_margin_ranges'], {
            'classified': {'min': 0.2, 'max': 0.7, 'samples': 2},
            'continuation_only': {'min': 0.2, 'max': 0.2, 'samples': 1}})
        json.dumps(report, allow_nan=False)

    def test_low_class_margin_has_its_own_rejection_reason(self):
        self.assertEqual(env['REJECTION_REASONS'].get(11), 'low_class_margin')

    def test_weak_selected_output_can_still_be_rejected_by_same_frame_pnp(self):
        stats = self.diagnostics()
        msg = front()
        stats.add(msg)
        self.assertEqual(env['frame_stage'](msg), 'pose_filtering')
        pairs = env['TrackingPairs']()
        pairs.add('detector', msg)
        pairs.add('tracker', NS(header=msg.header, reason=0, state=3,
                                measurement_matched=False, resumed=False,
                                prediction_only=True))
        self.assertEqual(stats.report()['totals']['selection_weak_outputs'], 1)
        self.assertEqual(pairs.counts['2d_selected_but_pnp_filtered'], 1)
        self.assertEqual(pairs.counts['pnp_output_but_backend_rejected'], 0)


if __name__ == '__main__':
    unittest.main()

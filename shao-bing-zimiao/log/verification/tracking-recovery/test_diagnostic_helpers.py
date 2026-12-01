#!/usr/bin/env python3
"""Pure-Python checks for scalar diagnostic classification and bounded pairing."""
import ast
from collections import Counter, OrderedDict
from pathlib import Path
from types import SimpleNamespace as NS
import unittest

root = Path(__file__).resolve().parents[3]
source = ast.parse((root/'scripts/diagnose_detection.py').read_text())
names = {'TRACKER_REASONS', 'PAIR_LABELS', 'frame_stage', 'TrackingPairs'}
nodes = [node for node in source.body if (
    isinstance(node, (ast.FunctionDef, ast.ClassDef)) and node.name in names) or (
    isinstance(node, ast.Assign) and any(
        isinstance(target, ast.Name) and target.id in names for target in node.targets))]
env = {'Counter': Counter, 'OrderedDict': OrderedDict}
exec(compile(ast.Module(body=nodes, type_ignores=[]), '<diagnostic helpers>', 'exec'), env)
TrackingPairs = env['TrackingPairs']
frame_stage = env['frame_stage']


def front(stamp=1, **changes):
    data = dict(header=NS(stamp=NS(sec=1, nanosec=stamp), frame_id='camera_optical'),
                foreground_components=1, data=[NS()], classified_candidates=1,
                filtered_candidates=1, selected_candidates=1, pose_outputs=1,
                pose_available=True, selection_status=1)
    data.update(changes)
    return NS(**data)


def back(stamp=1, **changes):
    data = dict(header=NS(stamp=NS(sec=1, nanosec=stamp), frame_id='odom'), reason=3,
                state=2, measurement_matched=True, resumed=False, prediction_only=False)
    data.update(changes)
    return NS(**data)


class DiagnosticHelpers(unittest.TestCase):
    def test_first_empty_stage_has_precedence(self):
        self.assertEqual(frame_stage(front(classified_candidates=0,
                                           selection_status=5)), 'classification')
        self.assertEqual(frame_stage(front(filtered_candidates=0,
                                           selection_status=6)), 'candidate_filters')

    def test_selection_causes_are_separate(self):
        expected = {2: 'temporal_confirmation', 3: 'selection_no_candidates',
                    4: 'selection_invalid_candidates', 5: 'association_rejected',
                    6: 'association_ambiguous', 7: 'selection_invalid_context'}
        for reason, label in expected.items():
            self.assertEqual(frame_stage(front(selected_candidates=0,
                                               selection_status=reason)), label)

    def test_legacy_selection_cause_is_not_invented(self):
        msg = front(selected_candidates=0)
        del msg.selection_status
        self.assertEqual(frame_stage(msg), 'temporal_confirmation_or_association')

    def test_out_of_order_same_stamp_backend_rejection(self):
        pairs = TrackingPairs()
        pairs.add('tracker', back(5, reason=5, measurement_matched=False,
                                  state=3, prediction_only=True))
        pairs.add('detector', front(5))
        self.assertEqual(pairs.counts['paired_frames'], 1)
        self.assertEqual(pairs.counts['pnp_output_but_backend_rejected'], 1)
        self.assertEqual(pairs.backend_rejections['position_gate'], 1)
        self.assertEqual(pairs.counts['backend_prediction_only'], 1)

    def test_different_stamps_never_pair_and_storage_is_bounded(self):
        pairs = TrackingPairs(capacity=4)
        for stamp in range(10):
            pairs.add('detector', front(stamp))
        pairs.add('tracker', back(99))
        self.assertFalse(pairs.counts['paired_frames'])
        self.assertEqual(len(pairs.detector), 4)
        self.assertEqual(pairs.evicted['detector'], 6)
        self.assertEqual(pairs.report()['unpaired_buffered']['tracker'], 1)

    def test_pnp_failure_is_separate_from_backend_rejection(self):
        pairs = TrackingPairs()
        pairs.add('detector', front(1, pose_outputs=0))
        pairs.add('tracker', back(1, reason=0, measurement_matched=False,
                                  state=3, prediction_only=True))
        self.assertEqual(pairs.counts['2d_selected_but_pnp_filtered'], 1)
        self.assertFalse(pairs.counts['pnp_output_but_backend_rejected'])
        pairs.add('detector', front(2, pose_available=False, pose_outputs=0))
        pairs.add('tracker', back(2, reason=0, measurement_matched=False))
        self.assertEqual(pairs.counts['2d_selected_but_pose_unavailable'], 1)

    def test_real_match_and_recovery_are_not_pure_prediction(self):
        pairs = TrackingPairs()
        pairs.add('detector', front())
        pairs.add('tracker', back(resumed=True))
        self.assertEqual(pairs.counts['pnp_output_backend_matched'], 1)
        self.assertEqual(pairs.counts['backend_resumed'], 1)
        self.assertFalse(pairs.counts['backend_prediction_only'])

    def test_initial_confirmation_is_not_rejection(self):
        for reason in (1, 2, 9, 12):
            with self.subTest(reason=reason):
                pairs = TrackingPairs()
                pairs.add('detector', front())
                pairs.add('tracker', back(reason=reason, state=1, measurement_matched=False))
                self.assertEqual(pairs.counts['pnp_output_backend_initializing_or_confirming'], 1)
                self.assertFalse(pairs.counts['pnp_output_but_backend_rejected'])

    def test_duplicates_do_not_recount_and_completed_storage_is_bounded(self):
        pairs = TrackingPairs(capacity=4)
        for stamp in range(10):
            for _ in range(2):
                pairs.add('detector', front(stamp))
                pairs.add('tracker', back(stamp))
        self.assertEqual(pairs.counts['paired_frames'], 10)
        self.assertEqual(len(pairs.completed), 4)
        self.assertFalse(pairs.detector)
        self.assertFalse(pairs.tracker)


if __name__ == '__main__':
    unittest.main()

#!/usr/bin/env python3
"""Checks for preview ordering, FPS and its overlay; no camera or GUI."""

from types import SimpleNamespace
import unittest

import numpy as np

from view_image import PreviewFPS, PreviewFrameSlot, draw_preview_fps


class PreviewFrameOrdering(unittest.TestCase):
    def setUp(self):
        self.slot = PreviewFrameSlot()
        self.endpoint = ('/image_raw', 'raw')
        self.slot.set_context(self.endpoint, {b'publisher-a'})

    @staticmethod
    def message(stamp_ns):
        sec, nanosec = divmod(stamp_ns, 1_000_000_000)
        return SimpleNamespace(header=SimpleNamespace(
            stamp=SimpleNamespace(sec=sec, nanosec=nanosec)))

    def test_first_frame_is_available_immediately(self):
        message = self.message(10_000_000_000)
        self.assertTrue(self.slot.offer(message, self.endpoint, now=10.0))
        self.assertTrue(self.slot.ready.is_set())
        self.assertEqual(self.slot.take(), (message, self.endpoint))
        self.assertFalse(self.slot.ready.is_set())
        self.assertIsNone(self.slot.take())

    def test_normal_monotonic_frames_keep_only_latest_pending_image(self):
        messages = [self.message(10_000_000_000 + index) for index in range(30)]
        for index, message in enumerate(messages):
            self.assertTrue(self.slot.offer(message, self.endpoint, now=index / 30))
        self.assertEqual(self.slot.take(), (messages[-1], self.endpoint))
        self.assertIsNone(self.slot.take())

    def test_late_and_duplicate_frames_do_not_overwrite_pending_or_consumed_watermark(self):
        newest = self.message(10_000_000_003)
        self.assertTrue(self.slot.offer(newest, self.endpoint, now=0.0))
        self.assertFalse(self.slot.offer(self.message(10_000_000_002), self.endpoint, now=0.01))
        self.assertFalse(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.02))
        self.assertEqual(self.slot.take(), (newest, self.endpoint))
        self.assertFalse(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.03))
        self.assertFalse(self.slot.ready.is_set())
        self.assertIsNone(self.slot.take())

    def test_integer_ros_nanoseconds_do_not_lose_precision_at_wall_clock_epoch(self):
        stamp_ns = 1_800_000_000_000_000_003
        self.assertTrue(self.slot.offer(self.message(stamp_ns), self.endpoint, now=0.0))
        newer = self.message(stamp_ns + 1)
        self.assertTrue(self.slot.offer(newer, self.endpoint, now=0.01))
        self.assertFalse(self.slot.offer(self.message(stamp_ns), self.endpoint, now=0.02))
        self.assertEqual(self.slot.take(), (newer, self.endpoint))

    def test_nanosecond_ordering_across_a_second_boundary(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_000), self.endpoint, now=0.0))
        self.assertFalse(self.slot.offer(self.message(9_999_999_999), self.endpoint, now=0.01))

    def test_zero_stamps_pass_in_arrival_order_without_erasing_positive_watermark(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.0))
        for now in (0.1, 0.2):
            zero = self.message(0)
            self.assertTrue(self.slot.offer(zero, self.endpoint, now=now))
            self.assertIs(self.slot.take()[0], zero)
        self.assertFalse(self.slot.offer(self.message(10_000_000_002), self.endpoint, now=0.3))
        self.assertTrue(self.slot.offer(self.message(10_000_000_004), self.endpoint, now=0.4))

    def test_transport_change_clears_pending_and_accepts_first_new_frame_immediately(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.0))
        compressed = ('/image_raw/compressed', 'compressed')
        self.slot.set_context(compressed, {b'publisher-a'})
        self.assertIsNone(self.slot.take())
        self.assertFalse(self.slot.offer(self.message(10_000_000_004), self.endpoint, now=0.01))
        restarted = self.message(10_000_000_001)
        self.assertTrue(self.slot.offer(restarted, compressed, now=0.01))
        self.assertEqual(self.slot.take(), (restarted, compressed))

    def test_disjoint_graph_publisher_set_accepts_restart_immediately(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.0))
        self.slot.set_context(self.endpoint, {b'publisher-b'})
        self.assertIsNone(self.slot.take())
        restarted = self.message(10_000_000_001)
        self.assertTrue(self.slot.offer(restarted, self.endpoint, now=0.01))
        self.assertEqual(self.slot.take(), (restarted, self.endpoint))

    def test_overlapping_or_stable_graph_sets_do_not_reset_multi_publisher_ordering(self):
        newest = self.message(10_000_000_003)
        self.assertTrue(self.slot.offer(newest, self.endpoint, now=0.0))
        for index, publishers in enumerate(({b'publisher-a', b'publisher-b'},
                                            {b'publisher-a', b'publisher-b'},
                                            {b'publisher-b'})):
            self.slot.set_context(self.endpoint, publishers)
            self.assertFalse(self.slot.offer(self.message(10_000_000_002), self.endpoint,
                                             now=0.01 * (index + 1)))
        self.assertEqual(self.slot.take(), (newest, self.endpoint))

    def test_temporary_empty_graph_retains_epoch_until_a_different_publisher_appears(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_003), self.endpoint, now=0.0))
        self.slot.set_context(self.endpoint, set())
        self.slot.set_context(self.endpoint, {b'publisher-a'})
        self.assertFalse(self.slot.offer(self.message(10_000_000_002), self.endpoint, now=0.01))
        self.slot.set_context(self.endpoint, set())
        self.slot.set_context(self.endpoint, {b'publisher-b'})
        self.assertTrue(self.slot.offer(self.message(10_000_000_001), self.endpoint, now=0.02))

    def test_large_backward_clock_jump_recovers_immediately_at_one_second_boundary(self):
        self.assertTrue(self.slot.offer(self.message(10_000_000_000), self.endpoint, now=0.0))
        self.assertFalse(self.slot.offer(self.message(9_000_000_001), self.endpoint, now=0.01))
        restarted = self.message(9_000_000_000)
        self.assertTrue(self.slot.offer(restarted, self.endpoint, now=0.02))
        self.assertEqual(self.slot.take(), (restarted, self.endpoint))
        self.assertTrue(self.slot.offer(self.message(9_000_000_001), self.endpoint, now=0.021))

    def test_short_bag_loop_recovers_after_bounded_positive_stamp_stall(self):
        self.assertTrue(self.slot.offer(self.message(10_800_000_000), self.endpoint, now=10.0))
        self.assertFalse(self.slot.offer(self.message(10_100_000_000), self.endpoint, now=10.5))
        self.assertFalse(self.slot.offer(self.message(10_200_000_000), self.endpoint, now=10.999))
        restarted = self.message(10_300_000_000)
        self.assertTrue(self.slot.offer(restarted, self.endpoint, now=11.0))
        self.assertEqual(self.slot.take(), (restarted, self.endpoint))
        self.assertTrue(self.slot.offer(self.message(10_300_000_001), self.endpoint, now=11.001))

    def test_zero_stamps_do_not_refresh_positive_epoch_recovery_deadline(self):
        self.assertTrue(self.slot.offer(self.message(10_800_000_000), self.endpoint, now=0.0))
        for now in (0.2, 0.7, 0.99):
            self.assertTrue(self.slot.offer(self.message(0), self.endpoint, now=now))
        restarted = self.message(10_100_000_000)
        self.assertTrue(self.slot.offer(restarted, self.endpoint, now=1.0))
        self.assertEqual(self.slot.take(), (restarted, self.endpoint))

    def test_identical_stamp_after_recovery_boundary_is_deliberately_a_new_epoch(self):
        # A frozen clock/restarted stream and a delayed duplicate are indistinguishable.
        repeated = self.message(10_000_000_000)
        self.assertTrue(self.slot.offer(repeated, self.endpoint, now=0.0))
        self.slot.take()
        self.assertFalse(self.slot.offer(repeated, self.endpoint, now=0.999))
        self.assertTrue(self.slot.offer(repeated, self.endpoint, now=1.0))
        self.assertEqual(self.slot.take(), (repeated, self.endpoint))


class PreviewFrameRate(unittest.TestCase):
    def test_thirty_new_frames_per_second(self):
        counter = PreviewFPS()
        for index in range(61):
            counter.record(index / 30)
        self.assertEqual(counter.value(2.0), 30.0)

    def test_gui_polls_do_not_count_as_frames_and_stall_reaches_zero(self):
        counter = PreviewFPS()
        for index in range(31):
            counter.record(index / 30)
        initial = counter.value(1.0)
        for _ in range(100):
            self.assertEqual(counter.value(1.0), initial)
        self.assertEqual(initial, 30.0)
        self.assertEqual(counter.value(1.5), 15.0)
        self.assertEqual(counter.value(2.01), 0.0)
        counter.record(2.02)
        self.assertEqual(counter.value(2.02), 1.0)

    def test_startup_uses_elapsed_intervals(self):
        counter = PreviewFPS()
        self.assertEqual(counter.value(10.0), 0.0)
        counter.record(10.0)
        self.assertEqual(counter.value(10.0), 0.0)
        counter.record(10.1)
        self.assertAlmostEqual(counter.value(10.1), 10.0)

    def test_overlay_stays_in_top_right_and_accepts_read_only_image(self):
        image = np.full((720, 1280, 3), 40, dtype=np.uint8)
        image.flags.writeable = False
        preview = draw_preview_fps(image, 29.8)
        np.testing.assert_array_equal(image, np.full_like(image, 40))
        np.testing.assert_array_equal(preview[:, :1070], image[:, :1070])
        np.testing.assert_array_equal(preview[48:], image[48:])
        self.assertTrue(np.any(preview[:48, 1070:] != image[:48, 1070:]))


if __name__ == '__main__':
    unittest.main()

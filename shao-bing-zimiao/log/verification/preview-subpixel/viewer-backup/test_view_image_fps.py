#!/usr/bin/env python3
"""Checks for preview FPS measurement and its display overlay; no camera or GUI."""

import unittest

import numpy as np

from view_image import PreviewFPS, draw_preview_fps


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

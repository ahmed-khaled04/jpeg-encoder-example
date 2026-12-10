#!/usr/bin/env python3
"""Tests for pave_automatic_control.py. Run: python3 -m unittest test_frame_source -v"""

import argparse
import os
import shutil
import tempfile
import unittest

import numpy as np

import pave_automatic_control as carlaAgent


def make_args(*argv):
    parser = argparse.ArgumentParser()
    carlaAgent.add_arguments(parser)
    return carlaAgent.apply_res(parser.parse_args(list(argv)))


class FrameContractTest(unittest.TestCase):

    def test_frame_is_exactly_460800_bytes(self):
        args = make_args()
        agent = carlaAgent.PaveCarla(args)
        frame = agent.game_step(args, 0, 0, 1, 2)          # same call as carla_agent.py
        self.assertEqual(len(frame), 460800)
        self.assertEqual(carlaAgent.FRAME_BYTES, 460800)

    def test_values_are_bytes_and_alpha_is_opaque(self):
        args = make_args()
        frame = np.asarray(carlaAgent.PaveCarla(args).game_step(args, 0), np.int64)
        self.assertTrue(((frame >= 0) & (frame <= 255)).all())
        self.assertTrue((frame.reshape(-1, 4)[:, 3] == 255).all())

    def test_bgra_and_rgba_are_channel_swaps(self):
        bgra = np.asarray(carlaAgent.PaveCarla(make_args()).game_step(None, 0)).reshape(-1, 4)
        rgba_args = make_args("--pixel-format", "rgba")
        rgba = np.asarray(carlaAgent.PaveCarla(rgba_args).game_step(None, 0)).reshape(-1, 4)
        np.testing.assert_array_equal(bgra[:, [2, 1, 0, 3]], rgba)

    def test_output_types(self):
        for kind, expected in (("list", list), ("bytes", bytes), ("numpy", np.ndarray)):
            args = make_args("--frame-output", kind)
            frame = carlaAgent.PaveCarla(args).game_step(args, 0)
            self.assertIsInstance(frame, expected)
            self.assertEqual(len(frame), 460800)

    def test_frame_changes_with_time_and_repeats_within_a_frame(self):
        args = make_args("--fps", "20")                     # one frame per 50 ms
        agent = carlaAgent.PaveCarla(args)
        f0 = agent.game_step(args, 0)
        f0_again = agent.game_step(args, 10 * 1000000)      # 10 ms later: same frame
        f1 = agent.game_step(args, 50 * 1000000)            # 50 ms later: next frame
        self.assertIs(f0, f0_again)
        self.assertNotEqual(f0, f1)

    def test_deterministic(self):
        a = carlaAgent.PaveCarla(make_args()).game_step(None, 123456789)
        b = carlaAgent.PaveCarla(make_args()).game_step(None, 123456789)
        self.assertEqual(a, b)

    def test_works_with_parser_that_lacks_our_options(self):
        # carla_agent.py may have its own argparse with only --res; defaults must kick in.
        args = argparse.Namespace(res="480x240", width=480, height=240)
        self.assertEqual(len(carlaAgent.PaveCarla(args).game_step(args, 0)), 460800)
        self.assertEqual(len(carlaAgent.PaveCarla(None).game_step(None, 0)), 460800)

    def test_wrong_resolution_is_rejected(self):
        with self.assertRaises(ValueError):
            carlaAgent.PaveCarla(make_args("--res", "640x480"))

    def test_carla_options_are_accepted(self):
        args = make_args("--host", "10.0.0.5", "--port", "2000")
        self.assertEqual(len(carlaAgent.PaveCarla(args).game_step(args, 0)), 460800)


class ImageFolderTest(unittest.TestCase):

    def setUp(self):
        try:
            from PIL import Image
        except ImportError:
            self.skipTest("Pillow not installed")
        self.dir = tempfile.mkdtemp()
        for i, colour in enumerate([(255, 0, 0), (0, 255, 0)]):
            Image.new("RGB", (100, 50), colour).save(os.path.join(self.dir, "%d.png" % i))

    def tearDown(self):
        shutil.rmtree(self.dir, ignore_errors=True)

    def test_images_are_resized_ordered_and_looped(self):
        args = make_args("--source", "images", "--source-path", self.dir, "--fps", "1")
        agent = carlaAgent.PaveCarla(args)
        first = np.asarray(agent.game_step(args, 0)).reshape(240, 480, 4)
        second = np.asarray(agent.game_step(args, 1000000000)).reshape(240, 480, 4)
        looped = np.asarray(agent.game_step(args, 2000000000)).reshape(240, 480, 4)
        self.assertEqual(tuple(first[0, 0]), (0, 0, 255, 255))     # red in BGRA
        self.assertEqual(tuple(second[0, 0]), (0, 255, 0, 255))    # green
        np.testing.assert_array_equal(first, looped)

    def test_missing_folder_is_a_clear_error(self):
        with self.assertRaises(ValueError):
            carlaAgent.PaveCarla(make_args("--source", "images", "--source-path", "nope"))


if __name__ == "__main__":
    unittest.main()

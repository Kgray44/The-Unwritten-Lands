"""Run python -B Tools/TestWavePattern.py. Synthetic luma arrays only."""
import json
import unittest
from unittest.mock import patch
from pathlib import Path

import numpy as np

if __package__:
    from . import WavePattern as wave
else:
    import WavePattern as wave


class PatternTests(unittest.TestCase):
    def test_spacing_at_three_scales(self):
        y, x = np.indices((480, 480))
        for (a, b), period in zip(wave.BANDS, (10, 24, 60)):
            with self.subTest(period=period):
                field = 128 + 40*np.sin(2*np.pi*(.8*x + .6*y)/period)
                band = wave.measure(field)[f"{a}-{b}px"]
                self.assertGreater(band["alignment"], .97)
                self.assertGreater(band["repeat"], .86)
                self.assertLessEqual(abs(band["lag_px"]-period), 1)
                self.assertAlmostEqual(band["rms"], 40/np.sqrt(2), places=2)

    def test_random_and_periodic_equal_contrast(self):
        y, _ = np.indices((480, 480))
        waves = 40*np.sin(2*np.pi*y/24)
        noise = np.random.default_rng(109).normal(size=y.shape)
        irr = wave.measure(120 + noise * waves.std()/noise.std())["16-40px"]
        aligned = wave.measure(120 + waves)["16-40px"]
        self.assertLess(irr["alignment"], .16)
        self.assertLess(irr["repeat"], .30)
        self.assertGreater(aligned["repeat"], .93)
        self.assertGreater(aligned["alignment"], .98)

    def test_no_texture(self):
        stats = wave.summarize([wave.measure(np.full((200, 200), 65))])
        for band in stats.values():
            self.assertIsNone(band["alignment"])
            self.assertIsNone(band["repeat"])
            self.assertEqual(band["frames"], 0)
        json.dumps(stats, allow_nan=False)

    def test_limits_and_consecutive_frames(self):
        with self.assertRaises(ValueError):
            wave.measure(np.ones((191, 900)))
        with self.assertRaises(ValueError):
            wave.burst(Path("."), 0, 65, (0, 0, 1, 1))
        frame = (200, 200), (0, 0, 200, 200), np.zeros((200, 200))
        with patch.object(wave, "pixels", return_value=frame) as mock:
            wave.burst(Path("."), 730, 2, (0, 0, 1, 1))
            self.assertEqual(mock.call_count, 2)
            self.assertEqual(mock.call_args.args[0].name, "ScreenShot00731.png")
            self.assertEqual(mock.call_args.args[2], (200, 200))


if __name__ == "__main__":
    unittest.main()

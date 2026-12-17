"""In-memory controls. Run python -B Tools/TestNightAudit.py."""
import json
from pathlib import Path
import unittest
from unittest.mock import patch

import numpy as np
from PIL import Image

if __package__:
    from . import NightAudit
else:
    import NightAudit


class NightTests(unittest.TestCase):
    def test_endpoints_and_near_limits(self):
        gray = np.array([0, 8, 9, 64, 192, 246, 247, 255], dtype=np.uint8)
        row = NightAudit.measure(np.repeat(gray[None, :, None], 3, axis=2))
        self.assertEqual(row["black_pct"], 12.5)
        self.assertEqual(row["white_pct"], 12.5)
        for field in ("near_black_pct", "near_white_pct", "shadows_pct", "highlights_pct"):
            self.assertEqual(row[field], 25)
        self.assertEqual(row["shadows_b_minus_r"], 0)

    def test_tint_and_clipped_channel(self):
        row = NightAudit.measure(np.array([[[10, 20, 40], [255, 211, 200]]], dtype=np.uint8))
        self.assertEqual(row["any_channel_255_pct"], 50)
        self.assertEqual(row["white_pct"], 0)
        self.assertEqual(row["shadows_b_minus_r"], 30)
        self.assertEqual(row["highlights_b_minus_r"], -55)

    def test_only_dark_neighbours(self):
        gray = np.array([[0, 4], [1, 200]], dtype=np.uint8)
        row = NightAudit.measure(np.repeat(gray[:, :, None], 3, axis=2))
        self.assertEqual(row["dark_pairs_pct"], 50)
        self.assertEqual(row["dark_edges_pct"], 50)
        self.assertEqual(row["edges_pct"], 75)

    def test_order_crop_and_size(self):
        with patch.object(Image, "open", side_effect=lambda *a, **kw: Image.new("RGB", (4, 2))) as opened:
            summary = NightAudit.audit(Path("shots"), 215, (0., .5, 1., 1.))
            self.assertEqual(opened.call_count, 8)
            self.assertEqual(opened.call_args.args[0].name, "ScreenShot00222.png")
            self.assertEqual(summary["crop_px"], (0, 1, 4, 2))
            self.assertEqual(summary["median"]["black_pct"], 100)
            self.assertIsNone(summary["median"]["shadows_b_minus_r"])
            json.dumps(summary, allow_nan=False)
            with self.assertRaises(ValueError):
                NightAudit.audit(Path("shots"), 191, expected=(5, 2))


if __name__ == "__main__":
    unittest.main()

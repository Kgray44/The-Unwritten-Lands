"""Synthetic controls. Run python -B Tools/TestGustAudit.py."""

from io import StringIO
import json
import unittest
from unittest.mock import patch

try:
    import numpy as np
    if __package__:
        from . import GustAudit, WindMotion
    else:
        import GustAudit, WindMotion
except ModuleNotFoundError as exc:
    if exc.name not in ("PIL", "numpy"):
        raise
    raise unittest.SkipTest("Requires optional numpy and Pillow") from exc


class GustTests(unittest.TestCase):
    def test_display_delay_and_calm(self):
        a = np.random.default_rng(109).normal(size=240)
        line = np.column_stack([a,np.roll(a,16),np.roll(a,32)])
        for samples,expected in ((line,1.6),(line[:,::-1],-1.6)):
            for pair in GustAudit.display_lag(samples,.1).values():
                self.assertEqual(pair["lag_s"],expected)
                self.assertAlmostEqual(pair["r"],1.)
        self.assertTrue(all(p is None for p in GustAudit.display_lag(line*0,.1).values()))

    def test_repeat_and_synchrony(self):
        t = np.arange(1800) * .1
        wave = np.sin(2*np.pi*t/15)
        data = np.column_stack([t, wave, 2*wave+3, np.ones_like(t)])
        stream = StringIO()
        np.savetxt(stream, data)
        stream.seek(0)
        report = GustAudit.trace(stream, .1, True)
        self.assertEqual(report["constant_columns"], [2])
        for key in ("levels", "increments"):
            result = report[key]
            self.assertAlmostEqual(result["near_15s"]["r"]["median"], 1.)
            self.assertAlmostEqual(result["synchrony"]["pair_r"]["median"], 1.)
        json.dumps(report, allow_nan=False)

    def test_irregular_smooth_traces(self):
        rng = np.random.default_rng(109)
        field = np.column_stack([np.convolve(rng.normal(size=1819),
                                             np.hanning(20), "valid") for _ in range(8)])
        report = GustAudit.audit(field, .1)
        for key in ("levels", "increments"):
            result = report[key]
            self.assertLess(result["highest_median_10_to_30s"]["r"]["median"], .2)
            self.assertLess(result["synchrony"]["absolute_pair_r"]["median"], .15)

    def test_short_burst_uniform_lighting(self):
        frames = [((12, 12), (0, 0, 12, 12), np.full((12, 12), i*8, dtype=np.int16))
                  for i in range(10)]
        with patch.object(WindMotion, "pixels", side_effect=frames):
            report = GustAudit.images(list(map(str, range(10))), (0, 0, 1, 1), .4)
        self.assertEqual(report["mean_activity"], 0.)
        self.assertIsNone(report["levels"]["near_15s"])
        self.assertIsNone(report["levels"]["synchrony"]["pair_r"])

    def test_invalid(self):
        with self.assertRaises(ValueError):
            GustAudit.trace(StringIO("0 1\n.1 2\n.5 3\n" * 4), .1, True)
        for data in ([[float("nan")]]*20, [[1]]*7, [[1]*65]*10):
            with self.assertRaises(ValueError):
                GustAudit.audit(data, .1)


if __name__ == "__main__":
    unittest.main()

"""Check fixed-camera comparisons with small, in-memory luminance samples."""
import unittest
from unittest.mock import patch

try:
    import WindMotion as motion
except ModuleNotFoundError as exc:
    if exc.name not in ("numpy", "PIL"):
        raise
    motion=None


@unittest.skipUnless(motion, "Optional Pillow and numpy analysis stack")
class MotionTests(unittest.TestCase):
    def burst(self, samples, interval=.4):
        def read(index, crop, expected):
            arr=motion.np.array([samples[index]], dtype=motion.np.int16)
            return (arr.size,1),(0,0,arr.size,1),arr
        with patch.object(motion, "pixels", side_effect=read):
            return motion.measure(list(range(len(samples))), interval=interval)

    def test_brightness_and_duplicate(self):
        run=self.burst([[10,20,30],[32,42,52],[32,42,52]])
        self.assertEqual(run["duplicate_pairs"],1)
        self.assertEqual(run["union_changed_pct"],0)
        self.assertEqual(run["pairs"][0]["brightness_shift"],22)

    def test_compare_to_worst_interval(self):
        active=self.burst([[0,0,0,0,0],[255,8,0,0,0],[255,0,0,0,0]])
        still=self.burst([[8,0,0,0,0],[0]*5,[0]*5])
        report=motion.compare(active,still)
        self.assertEqual(report["end_frames_above_control_max"],[1])
        self.assertEqual(active["median_changed_pct"],30)
        self.assertEqual(active["union_changed_pct"],40)

    def test_incompatible_bursts(self):
        x=[[1,1,1],[1,2,3]]
        for other in (self.burst(x,.5),self.burst(x+x),self.burst([[1],[2]])):
            with self.assertRaises(ValueError):
                motion.compare(self.burst(x),other)

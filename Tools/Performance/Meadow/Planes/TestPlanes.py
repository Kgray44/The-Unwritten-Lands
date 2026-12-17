import tempfile
import unittest
from pathlib import Path

from . import Trial as t


class TestPlanes(unittest.TestCase):
    def test_no_face_or_fit_changes(self):
        before = t.checked(t.ROOT, t.HEADER)
        t.checked(t.ROOT, t.TEST)
        after = t.change(before)
        self.assertEqual(after.replace(t.CANDIDATE, t.ORIGINAL), before)
        self.assertEqual(after.split("double EdgeGap")[1], before.split("double EdgeGap")[1])
        self.assertIn("+++ b/" + t.HEADER, t.patch(t.ROOT))
        with self.assertRaises(ValueError):
            t.change(after)
        with self.assertRaises(ValueError):
            t.change(before + before)

    def test_refuse_drift(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source = root / t.HEADER
            source.parent.mkdir(parents=True)
            for data in (b" ", b"." * 65537):
                source.write_bytes(data)
                with self.assertRaises(ValueError):
                    t.patch(root)

    def test_median_of_pairs(self):
        rows = "".join(f"pair {i} {2+i} {1+i}\n" for i in range(12))
        result = ("case A\n" + rows) * 3
        report = list(t.summary(result))
        self.assertEqual(report[0][1:4], (7.5, 6.5, 1.0))
        self.assertEqual(report[-1][-1], 12)
        for broken in (result[:-7], result.replace("pair 4", "pair 1"),
                       result.replace(" 2 1\n", " nan 0\n")):
            with self.assertRaises(ValueError):
                list(t.summary(broken))

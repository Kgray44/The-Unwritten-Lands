"""Coverage checks for the separate native first-submission experiment."""
from copy import deepcopy
import unittest

from . import TurnReceipt as R, TurnSurvey as T, TurnWork as W
from .TestTurnReceipt import CMD, DONE, REV
from .TestTurnWork import native, joined


class TurnProof(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = native()
        seen = set()
        for _, row in cls.rows:
            row["proof"] = [[key, 2 if key in seen else 1] for key, *_ in row["added"]]
            seen.update(key for key, *_ in row["added"])
        cls.text = joined(cls.rows, proof=True)
        events, cls.samples, _ = R.session(cls.text, 7, True, True, True, True)
        cls.census = events[5]

    def test_coverage(self):
        report = R.parse(self.text, DONE, REV, lens=True, track=True, work=True, proof=True)
        proof = report["pre_submission_equality"]
        self.assertEqual((proof["exact_returns"], proof["exact_plants"], proof["bare_returns"]), (2,2,2))
        self.assertTrue(proof["same_seed_and_order"] and proof["same_translation_rotation_scale_bits"])
        self.assertFalse(proof["performance_comparison"])
        self.assertNotIn("work", report)

    def test_separate_control(self):
        with self.assertRaises(ValueError):
            T.settings(CMD+" -TurnLens -TurnTrack -TurnProof")
        with self.assertRaises(ValueError):
            R.parse(self.text, DONE, REV, lens=True, track=True, work=True)
        with self.assertRaises(ValueError):
            R.parse(self.text, DONE, REV, lens=True, track=True, proof=True)
        for old, new in (("-TurnProof", ""), ('"proof": true', '"proof": 1'), ('"proof": []', '"extra": []')):
            self.assertIn(old, self.text)
            with self.assertRaises(ValueError):
                R.parse(self.text.replace(old, new, 1), DONE, REV, lens=True, track=True, work=True, proof=True)

    def test_cold_and_reused(self):
        lines = [f"LogTemp: Display: GENESIS_PLACEMENT seq={row['seq']} key={key} candidates=144 "
                 f"habitat=110 fits=2 seats={count} fit_ns=1700 seat_ns={2300*count}\r\n"
                 for _, row in self.rows for key, count, *_ in row["added"]]
        cold = "".join(lines)
        totals = R.placement(cold, self.rows, 0)
        self.assertEqual((totals["cold_tiles"], totals["seats"], totals["fit_ns"]), (7, 4, 11900))
        # A cache hit omits only the populated exact return.
        cached = cold.replace(lines[3], "")
        self.assertEqual(R.placement(cached, self.rows, 1)["seats"], 3)
        checked = "".join(line.rstrip()+(" bed_checks=0" if "seats=0" in line else " bed_checks=75")+"\n"
                          for line in lines)
        self.assertEqual(R.placement(checked, self.rows, 0)["bed_checks"], 300)
        for invalid in (checked.replace(" bed_checks=0", "", 1), checked.replace("bed_checks=0", "bed_checks=8")):
            with self.assertRaises(ValueError):
                R.placement(invalid, self.rows, 0)
        for broken in (cached, cold.replace(lines[0], lines[2]), cold.replace("fits=2", "fits=111"),
                       cold.replace("fit_ns=1700", "fit_ns=90000"), cold.replace("seats=1", "seats=0")):
            with self.assertRaises(ValueError):
                R.placement(broken, self.rows, 0)
        for omitted in (0, 4):
            with self.assertRaises(ValueError):
                R.placement(cold.replace(lines[omitted], ""), self.rows, 1)

    def test_reject_unmatched_keys_counts_and_status(self):
        for index, codes in ((0, [[5101,2],[5000,1],[5202,1]]), (1, [[5101,2]]), (109, []),
                             (109, [[5202,2],[5000,2]]), (109, [[5000,2]]), (109, [[5000,2],[5202,1]]),
                             *((109, [[5000,k],[5202,2]]) for k in (0, 1, 3, 4, True, 2.0))):
            rows = deepcopy(self.rows)
            rows[index][1]["proof"] = codes
            with self.subTest(codes=codes), self.assertRaises(ValueError):
                W.analyze(rows, 2., self.samples, self.census["populations_sha256"], self.census, 1, True)

    def test_capacity_and_unchanged_population(self):
        p = W.PlacementProof()
        for k in range(1,65):
            p.check([[k,1]], [(k,1024,0,0)], True)
        p.check([[23,2]], [(23,1024,0,0)], True)
        p.check([[65,1]], [(65,0,0,0)], True)
        for key, code, count in ((23,2,1023), (65,2,1), (66,1,1)):
            with self.assertRaises(ValueError):
                p.check([[key,code]], [(key,count,0,0)], True)
        with self.assertRaises(ValueError):
            W.PlacementProof().summary({"returns": 0, "return_plants": 0})


if __name__ == "__main__":
    unittest.main()

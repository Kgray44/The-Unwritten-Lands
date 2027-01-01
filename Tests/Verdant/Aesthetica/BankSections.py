"""Run with python -B Tests/Verdant/Aesthetica/BankSections.py."""
from pathlib import Path
import runpy
import unittest

module = runpy.run_path(str(Path(__file__).resolve().parents[3] /
                            "Tools/Verdant/Aesthetica/BankSections.py"))
audit, survey = module["audit"], module["survey"]


class BankTest(unittest.TestCase):
    def setUp(self):
        self.plan = [dict(id=str(i), begin=i/4, end=(i+1)/4,
                          width=2 if i < 40 else 4, role="shelf") for i in range(80)]
        self.parts = {str(i): [(.1, .9, "cap", "stone"),
                               (1.1, 1.8 if i < 40 else 2.7, "back", "stone")]
                      for i in range(80)}

    def report(self):
        return audit(self.plan, self.parts)

    def test_variable_width(self):
        a = self.report()
        for k, v in dict(length_m=20, target_m2=60, exposed_m2=39, near_fraction=1,
                         first_metre_fraction=.8, footprint_fraction=.65, owner_run_proxy_m=20).items():
            self.assertAlmostEqual(a[k], v)
        self.assertFalse(a["outside_study"] or a["wet_proof"] or a["visual_acceptance"])
        for row in self.parts.values():
            row[:1] = [(.45, .9, "cap", "stone"), (.1, .6, "cap", "stone")] * 2
        self.assertEqual(a, self.report())

    def test_twins_and_conflicts(self):
        for i in range(40):
            self.parts[str(i)][0] = (.1, .9, "other", "stone")
        self.assertEqual(self.report()["dense_front_proxy_m"], 20)
        self.assertEqual(self.report()["owner_run_proxy_m"], 10)
        self.assertEqual(self.report()["outside_study"], ["run"])
        self.parts["0"].append((.15, .6, "cap", "stone"))
        self.assertRaises(ValueError, self.report)

    def test_no_ribbon_or_inland_substitute(self):
        for k in self.parts:
            self.parts[k] = [(.05, .1, "stripe", "stone")]
        a = self.report()
        self.assertEqual(a["outside_study"], ["first", "footprint"])
        self.assertAlmostEqual(a["exposed_m2"], 1)
        for s in self.plan:
            s["width"] = 4
            self.parts[s["id"]] = [(1.25, 3.85, "back", "stone")]
        self.assertAlmostEqual(self.report()["footprint_fraction"], .65)
        self.assertEqual(self.report()["near_fraction"], 0)

    def test_gap_and_protection(self):
        for i in range(35, 37):
            self.parts[str(i)] = []
        self.assertNotIn("gap", self.report()["outside_study"])
        self.parts["37"] = []
        self.assertIn("gap", self.report()["outside_study"])
        self.setUp()
        for i in range(36, 44):
            self.plan[i]["role"] = "protected"
        self.assertRaises(ValueError, self.report)
        for i in range(36, 44):
            self.parts[str(i)] = []
        a = self.report()
        self.assertEqual((a["length_m"], a["target_m2"], a["owner_run_proxy_m"]), (18, 54, 9))

    def test_fragment_discontinuity(self):
        for i in range(80):
            self.parts[str(i)] = [(.1,.3,"same","stone")] if i%2 else [(.3,.6,"same","stone")]
        a = self.report()
        self.assertEqual(a["owner_run_proxy_m"], .25)
        self.assertEqual(a["dense_front_proxy_m"], 0.)

    def test_length_weighting(self):
        self.plan.append(dict(id="last", begin=20., end=20.1, width=.625, role="shelf"))
        self.parts["last"] = []
        for i in range(64, 80):
            self.parts[str(i)] = []
        self.assertIn("near", self.report()["outside_study"])
        self.parts["last"] = [(.01, .6, "lip", "stone")]
        self.assertNotIn("near", self.report()["outside_study"])
        self.assertAlmostEqual(self.report()["near_fraction"], 16.1/20.1)
        self.assertIn("gap", self.report()["outside_study"])

    def test_gravel(self):
        for s in self.plan:
            s["role"] = "gravel"
        self.assertIn("gravel", self.report()["outside_study"])
        for row in self.parts.values():
            row[:] = [(a, b, k, "gravel") for a, b, k, _ in row]
        self.assertAlmostEqual(self.report()["gravel_fraction"], .65)
        self.assertFalse(self.report()["outside_study"])

    def test_reject_bad_inputs(self):
        for lo, hi in [(-.1, .2), (.6, .2), (.2, float("nan")), (0, 9)]:
            self.parts["0"] = [(lo, hi, "cap", "stone")]
            self.assertRaises(ValueError, self.report)
        self.parts["0"] = []
        self.plan[0]["end"] = .26
        self.assertRaises(ValueError, self.report)
        self.plan[0]["end"] = .25
        del self.parts["0"]
        self.assertRaises(ValueError, self.report)
        self.assertRaises(ValueError, audit, [], {})

    def test_shallow_opportunity_is_not_a_seat(self):
        rows = [dict(id=str(i), begin=i, end=i+1, supported_width=w, art_width=6.,
                     wet_shallow_width=6., dry_start=.25) for i, w in enumerate([.625, 4., 4., 4.])]
        r = dict(region="bay", stations=rows, station_count=4, length=4)
        a = survey([r])[0]
        self.assertEqual(a["paired_opportunity_m"], 3)
        self.assertFalse(a["wet_proof"] or a["coverage_proof"])
        del rows[2]
        self.assertEqual(survey([r])[0]["paired_opportunity_m"], 1)
        rows[0]["dry_start"] = float("nan")
        self.assertRaises(ValueError, survey, [r])


if __name__ == "__main__":
    unittest.main()

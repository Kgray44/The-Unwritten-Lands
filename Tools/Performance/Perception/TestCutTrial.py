"""Dry application, fixed-clock receipts and cut-only controls."""
from hashlib import sha256
import subprocess
import unittest

from . import CutReplay, CutTrial, FordReturn, TestFordReturn as sample


def candidate():
    data = sample.fixture().replace("-FleckShower ", "-FleckShower -MeadowCutStudy ")
    # The fifth tile moves three ticks earlier, without moving settlement.
    original = next(sample.tile(1003, 5))
    anchor = next(x for x in data.splitlines() if "FOAM_BATCH t=28.08333 " in x)
    extra = next(sample.tile(1000, 5))+"\n"+sample.row(1000, "CUT_ADD us=1500.003 over=1 populated=1")
    return data.replace(original+"\n", "").replace(anchor, extra+"\n"+anchor)


class Tests(unittest.TestCase):
    def test_study_comparison(self):
        report = FordReturn.parse(candidate(), study=True)
        self.assertEqual(report["last_frame"], 5)
        self.assertTrue(report["overrun"])
        self.assertEqual(report["extra_adds"], 1)
        self.assertAlmostEqual(report["extra_us"], 1500.003)
        with self.assertRaises(ValueError):
            FordReturn.parse(candidate())
        with self.assertRaises(ValueError):
            FordReturn.parse(sample.fixture(), study=True)

    def test_invalid_study(self):
        data = candidate()
        tag = sample.row(1000, "CUT_ADD us=1500.003 over=1 populated=1")
        for old, new in ((tag, tag+"\n"+tag), (tag, ""), ("over=1", "over=0"),
                         ("populated=1", "populated=0"), (tag, tag+"\n"+next(sample.tile(1000, 6))),
                         ("1500.003", "1400.000"), ("1500.003", "nan"),
                         ("-MeadowCutStudy", "-MeadowCutStudy -MeadowCutStudy"),
                         (next(sample.tile(1000, 5)), ""), (tag, tag.replace("[  0]", "[  1]"))):
            with self.subTest(old=old):
                edited = data.replace(old, new)
                self.assertNotEqual(data, edited)
                with self.assertRaises(ValueError):
                    FordReturn.parse(edited, study=True)

    def test_baseline_denominator(self):
        with self.assertRaises(ValueError):
            CutReplay.encode(FordReturn.parse(sample.fixture()))
        rows = [dict(frame=2+i//4*6, key=(i, 1), placement_us=None, count=90 if i < 47 else 65)
                for i in range(48)]
        case = dict(phase_keys=[81, 1, 48], returns=rows)
        self.assertEqual(CutReplay.encode(case).splitlines()[0], "2 0 1 90 -1")
        rows[-1]["key"] = rows[0]["key"]
        with self.assertRaises(ValueError):
            CutReplay.encode(case)

    def test_standalone_proposal(self):
        t = CutTrial
        diff = t.patch()
        # 089 added two lines before the private MeadowSettled member.
        # Only this hunk's positions may move.
        if "ECreekCurrent" in (t.ROOT/t.BASE/"Horizon.h").read_text(encoding="utf8"):
            self.assertEqual(diff.count("@@ -493,6 +489,10 @@"),1)
            original = diff.replace("@@ -493,6 +489,10 @@","@@ -491,6 +487,10 @@")
        else:
            original = diff
        self.assertEqual(sha256(original.encode()).hexdigest(),
                         "1fc66e4a81b584b1b436dff4f14f8452e6160df3f1e6d0b8962b92c0fa5b5450")
        self.assertEqual(diff.count("--- a/"), 4)
        self.assertIn("MeadowCutStudy", diff)
        self.assertIn("Recipe.Version==5 && MeadowRange==48.f", diff)
        self.assertIn("GetNetMode()==NM_Standalone", diff)
        self.assertIn("MeadowTiles.Contains(Key)", diff)
        self.assertIn("CutWindow.Cancel()", diff)
        self.assertNotIn("MeadowTiles.Remove", diff)
        self.assertNotIn("TickInterval", diff)
        for name in t.PINS:
            source = (t.ROOT/t.BASE/name).read_text(encoding="utf8")
            with self.assertRaises(ValueError):
                t.generate(name, source+" ")
            def offsets(s):
                return [i for i, v in enumerate(s.splitlines()) if "GENERATED_BODY" in v]
            if name == "Horizon.h":
                self.assertEqual(offsets(source), offsets(t.generate(name, source, windward=t.verify_sources(t.ROOT) == "windward7")))
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                       input=diff.encode(), cwd=t.ROOT, check=True, timeout=10)

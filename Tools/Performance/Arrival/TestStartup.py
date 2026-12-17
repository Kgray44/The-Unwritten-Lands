import json
from pathlib import Path
import tempfile
import unittest

from . import Startup as s
from .TestCohort import fixture


BEGIN = "LogSlate: Display: Flushing composite font cache on Game thread. Clearing 2 entries"
END = "LogSlate: Slate font cache was flushed"


def message(ms, text, frame=0):
    return f"[2026.12.17-13.03.{ms//1000:02d}:{ms%1000:03d}][{frame:3d}]{text}"


def source(minute, verbose=False):
    text = fixture("03")
    start = text.index("[2026.12.17-13.03.00:400]")
    end = text.index("[2026.12.17-13.03.01:200]")
    detail = ("LogPSOHitching: Verbose: Runtime compute PSO creation hitch (32.25 msec) for Resource "
              "PRIVATE in Pass PRIVATE (precache status: Missed) - Breadcrumbs: REDACT")
    extra = [message(310, BEGIN)]
    if verbose:
        text = text.replace(s.BASE, s.VERBOSE)
        start = text.index("[2026.12.17-13.03.00:400]")
        end = text.index("[2026.12.17-13.03.01:200]")
        extra.extend(message(326+i, detail.replace("compute", "graphics") if i < 10 else detail)
                     for i in range(101))
    text = (text[:start]+"\n".join(extra)+"\n"+text[start:end].replace("[  3]", "[  0]")+
            message(1120, END)+"\n"+text[end:].replace("[  3]", "[  1]", 1))
    return text.replace("-13.03.", "-13."+minute+".")


class Startup(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.a, self.b = (Path(temp.name)/name for name in ("a.log", "b.log"))
        self.a.write_text(source("03"), encoding="utf8")
        self.b.write_text(source("04").replace("PRIVATE path", "private other"), encoding="utf8")

    def test_phase_separation(self):
        result = s.audit([self.a, self.b])
        self.assertEqual(result["distinct_user_dir_strings"], 2)
        row = result["launches"][0]
        self.assertEqual(row["first_motion_ms"], 920)
        self.assertEqual(row["frame_one_floor_ms"], 900)
        self.assertEqual(row["frame_zero_slate"]["span_ms"], 810)
        self.assertEqual(row["frame_zero_slate"]["to_motion_ms"], 100)
        self.assertEqual(row["frame_zero_slate"]["wait_warnings"], 3)
        self.assertEqual(row["through_frame_zero"]["at_least"], 100)
        self.assertEqual(row["through_frame_zero"]["split_skew"], 1)
        self.assertEqual(row["waits_before_motion"]["max_threshold_ms"], 400)
        self.assertIsNone(row["waits_after_motion"])
        for key in ("input_receipt_ms", "displayed_response_ms", "menu_ready_ms", "slow_creations"):
            self.assertIsNone(row[key])
        for token in ("REDACT", "PRIVATE", "2026.", "99117722", ".log"):
            self.assertNotIn(token, json.dumps(result, allow_nan=False))
        with self.assertRaises(ValueError):
            s.audit([self.a, self.a])

    def test_verbose_separate_arm(self):
        self.a.write_text(source("03", True))
        with self.assertRaises(ValueError):
            s.audit([self.a, self.b], verbose=True)
        self.b.write_text(source("04", True))
        with self.assertRaises(ValueError):
            s.audit([self.a, self.b])
        result = s.audit([self.a, self.b], verbose=True)
        self.assertEqual(result["distinct_user_dir_strings"], 1)
        costs = result["launches"][0]["slow_creations"]
        self.assertEqual(costs["compute"]["elapsed_ms"]["median"], 32.25)
        self.assertEqual(costs["graphics"]["logged"], 10)
        self.assertEqual(costs["compute"]["logged"], 91)
        self.assertNotIn("PRIVATE", json.dumps(result))
        for old, new in (("32.25", "nan"), ("Runtime graphics", "Runtime compute")):
            self.a.write_text(source("03", True).replace(old, new, 1))
            with self.assertRaises(ValueError):
                s.audit([self.a, self.b], verbose=True)

    def test_absent_slate_boundaries_are_unknown(self):
        self.a.write_text(fixture("03"))
        result = s.audit([self.a, self.b])
        self.assertEqual(result["slate_coverage"], 1)
        self.assertIsNone(result["launches"][0]["frame_zero_slate"])

    def test_conflicts_and_partial_evidence(self):
        for old, new in ((END, ""), (BEGIN, "WAYFINDER transition=0 ms=.01"),
                         (BEGIN, BEGIN+"\n"+message(310, BEGIN)), ("Encountered 100", "Encountered 150"),
                         ("Encountered 100", "Encountered X"), ("200.000000ms", "Infms"),
                         ("-benchmark", "-benchmark -WayfinderReview"), ("Log file closed", "truncated")):
            self.a.write_text(source("03").replace(old, new, 1))
            with self.subTest(new=new), self.assertRaises(ValueError):
                s.audit([self.a, self.b])

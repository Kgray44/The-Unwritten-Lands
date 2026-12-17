"""python -B -m unittest Tools.Performance.Canopy.Passes.TestReview"""
from datetime import datetime
import json
from pathlib import Path
import tempfile
import unittest

from .Review import review, summarize, windows


class TestReview(unittest.TestCase):
    def test_scope_and_gauge(self):
        report = summarize(["GPU/Lights", "LightCount/All"], [["0", "0"], ["", "1"], ["2"]])
        scope = report["counters"]["GPU/Lights"]
        self.assertEqual((scope["positive"], scope["zeros"], scope["blank"]), (1, 1, 1))
        self.assertEqual(scope["stats"]["median"], 2)
        self.assertEqual(report["counters"]["LightCount/All"]["stats"]["median"], .5)
        self.assertIsNone(report["counters"]["GPU/ShadowDepths"])

    def test_no_invalid_or_duplicate(self):
        for v in ("-1", "nan", "inf"):
            with self.assertRaises(ValueError):
                summarize(["GPU/Lights"], [[v]])
        with self.assertRaises(ValueError):
            summarize(["DrawCall/Lights"]*2, [["2", "3"]])

    def test_pressure(self):
        value = summarize(["GPUMem/LocalBudgetMB", "GPUMem/LocalUsedMB"],
                          [["0", "2"], ["10", ""], ["10", "12"]])
        self.assertEqual(value["local_budget_pct"]["n"], 1)
        self.assertEqual(value["local_budget_pct"]["median"], 120)

    def test_incomplete_sequence(self):
        with self.assertRaises(ValueError):
            windows("", ["FaceRoute", "FaceSequence"], datetime(2026, 1, 1))

    def test_binding_trim_and_redaction(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory)/"test.log"
            table = log.with_suffix(".csv")
            uid = "B"*32
            text = ("LogInit: Command Line: -WakeProfile -REDACT\n"
                    f"[2026.01.01-00.00.00:000][  0]Capture started. CSV ID: {uid}\n"
                    "Capture Ended. Writing CSV\nGENESIS_WAKE PASS timing route\nLog file closed,")
            log.write_text(text, encoding="utf-8")
            table.write_text("EVENTS,FrameTime\n"+"REDACT,16\n"*13+"EVENTS,FrameTime\n"
                             f"[HasHeaderRowAtEnd],1,[CSVID],{uid},[commandline],-WakeProfile\n",
                             encoding="utf-8")
            result = review(log, table)
            self.assertEqual(result["retained"]["n"], 3)
            self.assertNotIn("REDACT", json.dumps(result))
            self.assertNotIn(uid, json.dumps(result))
            for bad in (text.replace(uid, "A"*32), text.replace("-REDACT", "-FaceShots"),
                        text.replace("PASS", "FAIL")):
                log.write_text(bad, encoding="utf-8")
                with self.assertRaises(ValueError):
                    review(log, table)

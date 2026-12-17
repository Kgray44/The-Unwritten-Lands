"""Keep pressure history and game-thread accounting on the same opening."""
import unittest

from . import StartWindow, WorkReceipt
from .TestWork import fixture
from ..Atmosphere import Opening, TestOpening
from ..Governor import Deferral


class StartWindowTests(unittest.TestCase):
    def test_crossing_and_boundaries(self):
        dt = [500.]*5 + [25.]*40 + [500.]*12
        span = lambda a, b: (a, b)
        self.assertEqual(StartWindow.split(dt, 45, span),
                         dict(first_second=(5, 45), after_first_second=(45, 52)))
        self.assertEqual(StartWindow.split(dt, 44, span),
                         dict(first_second=None, after_first_second=None))
        dt[5] = 1001.
        self.assertEqual(StartWindow.split(dt, 44, span)["first_second"], (5, 6))
        dt[5] = 26.
        self.assertEqual(StartWindow.split(dt, 44, span)["first_second"], None)
        self.assertEqual(StartWindow.split(dt, 45, span)["first_second"], (5, 45))
        for bad in (5, 52):
            with self.assertRaises(ValueError):
                StartWindow.split(dt, bad, span)

    def test_no_reset_of_pressure_policy(self):
        header, rows, marks = TestOpening.capture()
        rows[5][3:5] = ["92", "100"]
        report = Opening.analyze(header, rows, marks)
        self.assertEqual(report["first_second"]["end_exclusive"], 43)
        self.assertEqual(report["first_second"]["pacing"]["over_33_3_ms"], 3)
        self.assertEqual(report["after_first_second"]["pacing"]["over_33_3_ms"], 0)
        self.assertEqual(report["after_first_second"]["end_exclusive"], len(rows)-5)
        budget = Deferral.measure(header, rows, report)
        a, b = budget["first_second"], budget["after_first_second"]
        self.assertEqual(a["identity_rows"]+b["identity_rows"], len(rows)-10)
        self.assertEqual(a["end_exclusive"], b["begin_raw"])
        self.assertEqual(b["gauge_rows"]["critical"], 0)
        self.assertGreater(b["held_only_critical"], 0)
        for k, value in budget["retained"]["advisory_rows"].items():
            self.assertEqual(a["advisory_rows"][k]+b["advisory_rows"][k], value)

    def test_work_does_not_reslice_by_callback_time(self):
        _, log, header, rows, report = fixture()
        self.assertIsNone(WorkReceipt.verify(log, header, rows, report, True)["first_second"])
        report.update(first_second=dict(begin_raw=5, end_exclusive=9),
                      after_first_second=dict(begin_raw=9, end_exclusive=25))
        audit = WorkReceipt.verify(log, header, rows, report, True)
        self.assertEqual(audit["first_second"]["callback_ms"], 100.)
        self.assertEqual(audit["first_second"]["steps"], 24)
        self.assertEqual(audit["after_first_second"]["steps"], 96)
        report["after_first_second"]["begin_raw"] = 10
        with self.assertRaises(ValueError):
            WorkReceipt.verify(log, header, rows, report, True)

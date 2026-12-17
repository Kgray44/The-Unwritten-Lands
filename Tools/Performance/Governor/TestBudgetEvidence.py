import unittest

from . import BudgetEvidence as probe


HEADER = ["EVENTS", probe.DISPATCH, probe.COLLECT]
ROWS = [["", "0", "1"], ["", "2", "0"], ["", "0", "2"], ["", "3", "0"]]


def fixture():
    text = "GENESIS_BUDGET begin\nCapture started. CSV ID: private\n"
    for i in (1, 2, 3):
        text += (f"GENESIS_BUDGET seq={i} dispatch={i*60} collect={i*60+1} "
                 "queue_ms=0.4200 query_ms=0.0172 lag_ms=9.4578 "
                 "local=80 budget=100 nonlocal=0 system_budget=0 pool=200 required=-1 cached=-1 over=-1 pressure=2\n")
    return text+"Capture Ended. Writing CSV\nGENESIS_BUDGET end outstanding=0\nLog file closed,\n"


class ReceiptTests(unittest.TestCase):
    def test_edge_pairs_and_missing_segments(self):
        report = probe.verify(fixture(), HEADER, ROWS, True)
        self.assertEqual((report["leading_collections"], report["samples"], report["trailing_requests"]), (1, 1, 1))
        self.assertEqual(report["min_spare_bytes"], 20)
        self.assertEqual(report["local_pct"]["median"], 80)
        self.assertEqual(report["valid_nonlocal"], 0)
        self.assertIsNone(report["streaming"]["required_bytes"])
        self.assertNotIn("private", str(report))
        self.assertNotIn("dispatch=", str(report))

    def test_segment_churn_and_zero_usage(self):
        text = fixture().replace("local=80 budget=100", "local=0 budget=0").replace("pressure=2", "pressure=0")
        text = text.replace("system_budget=0", "system_budget=9")
        result = probe.verify(text, HEADER, ROWS, True)
        self.assertEqual((result["valid_local"], result["valid_nonlocal"]), (0, 1))
        self.assertIsNone(result["local_pct"])
        self.assertEqual(result["nonlocal_bytes"]["median"], 0)

    def test_reject_bad_rows(self):
        for old, new in (("seq=2", "seq=7"), ("collect=121", "collect=120"), ("budget=100", "budget=0"),
                         ("pressure=2", "pressure=1"), ("0.4200", "3000.0000"), ("pool=200", "pool=0"),
                         ("end outstanding=0", "capped"), ("begin", "unavailable adapter")):
            with self.assertRaises(ValueError):
                probe.verify(fixture().replace(old, new), HEADER, ROWS, True)
        for rows in (ROWS*2, ROWS[::-1], ROWS[::2], [["", "1", "2"]], [["", "nan", "2"]]):
            with self.assertRaises(ValueError):
                probe.verify(fixture(), HEADER, rows, True)
        with self.assertRaises(ValueError):
            probe.verify(fixture(), HEADER+[probe.DISPATCH], ROWS, True)

    def test_gate(self):
        self.assertIsNone(probe.verify("stock", [], [], False))
        for text, columns in ((fixture(), []), ("stock", HEADER)):
            with self.assertRaises(ValueError):
                probe.verify(text, columns, ROWS, False)
        probe.control("project -BudgetProbe -PairAudit", True)
        for value in ("", "-BudgetProbe -BudgetProbe", "-budgetprobe=0"):
            with self.assertRaises(ValueError):
                probe.control(value, True)
        with self.assertRaises(ValueError):
            probe.control("-BudgetProbe", False)


if __name__ == "__main__":
    unittest.main()

"""Synthetic command, layout and CSV row fixtures."""
import json
import unittest

from . import ViewEvidence as evidence, ViewTrial


def fixture():
    role = ("GENESIS_VIEW_AUDIT role=host n=4 view=1000x620 output=1000x600@0,10 "
            "raster=669x401@0,0 secondary=1.000000000 primary=1 filter=0 aa=4 screen=1 "
            "cuts=0 changes=1 unknown=1 fov=74.00000,75.00000")
    log = "\n".join([
        "Capture started. CSV ID: private",
        "GENESIS_VIEW_AUDIT begin roles=2 trim=5",
        'CSVEvent "Cmd: Input.-key Four" [Frame 0]',
        'CSVEvent "Cmd: CsvProfile STOP" [Frame 13]',
        "Capture Stop requested",
        role,
        role.replace("host", "peer").replace("669x401", "701x400"),
        "GENESIS_VIEW_AUDIT complete raw=14 trimmed=4",
        "LogCsvProfiler: Display:   Frames : 14",
        "Log file closed,",
    ])
    return log, ["EVENTS", "ULViewOrdinal"], [["private", str(i+1)] for i in range(14)]


class ViewEvidence(unittest.TestCase):
    def test_both_roles_and_no_private_fields(self):
        data = fixture()
        report = evidence.verify(*data, True)
        self.assertEqual(report["samples_each"], 4)
        self.assertEqual(report["peer"]["raster"], [0, 0, 701, 400])
        self.assertEqual(report["host"]["output"], [0, 10, 1000, 600])
        self.assertEqual(report["host"]["aa_method"], "TSR")
        self.assertIsNone(report["display_resolution"])
        self.assertNotIn("private", json.dumps(report))
        with self.assertRaises(ValueError):
            evidence.verify(*data, False)
        with self.assertRaises(ValueError):
            evidence.verify("", data[1], data[2], False)
        self.assertIsNone(evidence.verify("ordinary", ["EVENTS"], [], False))

    def test_wrong_rows(self):
        text, head, rows = fixture()
        for column in ("", "nan", "0", "inf", "14", "3.5"):
            with self.assertRaises(ValueError):
                evidence.verify(text, head, rows[:2]+[["", column]]+rows[3:], True)
        for header in (head[:-1], head+[head[1]]):
            with self.assertRaises(ValueError):
                evidence.verify(text, header, rows, True)
        with self.assertRaises(ValueError):
            evidence.verify(text, head, rows[:-1], True)

    def test_reject_invalid_layout_and_order(self):
        text, head, rows = fixture()
        for src, dest in (("role=host", "role=peer"), ("view=1000", "view=999"), ("n=4", "n=3"),
                          ("669x401", "0x401"), ("1.000000000", "0.000000000"), ("primary=1", "primary=2"),
                          ("aa=4", "aa=6"), ("changes=1", "changes=4"), ("unknown=1", "unknown=5"),
                          ("cuts=0", "cuts=5"), ("74.00000", "79.00000"), ("Frames : 14", "Frames : 15"),
                          ("Frame 13", "Frame 12"), ("trimmed=4", "trimmed=5"), ("trim=5", "trim=0"),
                          ("Capture Stop requested", "GENESIS_VIEW_AUDIT incomplete")):
            with self.subTest(field=src), self.assertRaises(ValueError):
                evidence.verify(text.replace(src, dest, 1), head, rows, True)
        with self.assertRaises(ValueError):
            evidence.verify("GENESIS_VIEW_AUDIT repeated\n"+text, head, rows, True)

    def test_selector(self):
        evidence.control("UE -ViewAudit", True)
        evidence.control("UE", False)
        for token in ("-ViewAuditX", "-No=-ViewAudit", "-viewaudit", "-ViewAudit -ViewAudit",
                      "-ViewAudit -game", "-ViewAudit -NullRHI", "-ViewAudit -RenderOffscreen"):
            for enabled in (True, False):
                with self.assertRaises(ValueError):
                    evidence.control(token, enabled)

    def test_reviewed_patch(self):
        content = "".join(ViewTrial.patch(ViewTrial.ROOT))
        self.assertEqual(content.count("ViewAudit.Register();"), 1)
        self.assertEqual(content.count("ViewAudit.Unregister();"), 1)
        self.assertIn("UnrealTargetConfiguration.Development", content)
        for name in ViewTrial.BLOBS:
            with self.assertRaises(ValueError):
                ViewTrial.generate(name, (ViewTrial.ROOT/name).read_text(encoding="utf8")+"\n")

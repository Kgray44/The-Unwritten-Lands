"""Adversarial identity fixtures, never a live shader or view measurement."""
from pathlib import Path
import tempfile
import unittest

from .Capture import read_csv
from .SoilEvidence import ARMS, check_command, receipts


def fixture(arm):
    lines = [f"GENESIS_SOIL_BOUND role={r} arm={arm}" for r in ("host", "peer")]
    for phase in ("join", "finish"):
        lines.extend(f"GENESIS_SOIL_ARM phase={phase} role={r} arm={arm} mi=MI_{arm} master=M_{arm} verified=1"
                     for r in ("host", "peer"))
        lines.append(f"GENESIS_SOIL_SETTINGS phase={phase} texture=3 resolution=100.000 "
                     "pool=-1 dyn=0 screen=100.000 aa=4 vsync=0 cap=0.000")
        if phase == "join":
            lines.extend(("Capture started. CSV ID: private", 'CSVEvent "Cmd: CsvProfile STOP" [Frame 400]'))
    return "\n".join(["LogPython: " + s for s in lines] + ["GENESIS_PAIR PASS"])


class TestSoilEvidence(unittest.TestCase):
    def test_identity_and_limits(self):
        for arm in ARMS:
            check_command("-PairAudit -SoilArm="+arm, arm)
            report = receipts(fixture(arm), arm)
            self.assertEqual(report["arm"], arm)
            self.assertEqual(report["configured"]["pool"], -1)
            self.assertIsNone(report["measured_view_sizes"])
            self.assertIsNone(report["material_gpu_cost_ms"])
            self.assertNotIn("private", str(report))

    def test_control_and_fallback(self):
        text = fixture("Loam")
        for before, after in (("M_Loam ", "M_Changed "), ("MI_Loam ", "MI_Wrong "),
                              ("finish role=peer", "finish role=host"), ("cap=0.000", "cap=60.000"),
                              ("BOUND role=peer", "BOUND role=host"), ("dyn=0", "dyn=1"),
                              ("LogPython:", "Default Material will be used"),
                              ("LogPython:", "GENESIS_SOIL_BOUND role=peer arm=Loam\n")):
            with self.assertRaises(ValueError):
                receipts(text.replace(before, after, 1), "Loam")
        with self.assertRaises(ValueError):
            receipts(text, None)
        with self.assertRaises(ValueError):
            receipts(text, "LoamFaded")
        self.assertIsNone(receipts("stock", None))

    def test_stale_finish_receipt(self):
        lines = fixture("StreamDeposits").splitlines()
        lines[5], lines[7] = lines[7], lines[5]
        with self.assertRaises(ValueError):
            receipts("\n".join(lines), "StreamDeposits")

    def test_csv_alone_cannot_change_arms(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp, "trial.csv")
            header = "EVENTS,FrameTime\n"
            body = header + ",20\n"*12 + header + "[HasHeaderRowAtEnd],1,[csvid],ID,"

            def load(tail):
                path.write_text(body + tail + "\n")
                return read_csv(path, expected_id="ID", check_command=lambda cmd: check_command(cmd, "Loam"))

            load("[commandline],-SoilArm=Loam")
            for tail in ("", "[commandline],", "[commandline],-SoilArm=LoamFaded",
                         "[commandline],-SoilArm=Loam -SoilArm=Loam",
                         "[commandline],-SoilArm=Loam -SlateStudy",
                         "[commandline],-SoilArm=Loam,[commandline],-SoilArm=Loam"):
                with self.assertRaises(ValueError):
                    load(tail)


if __name__ == "__main__":
    unittest.main()

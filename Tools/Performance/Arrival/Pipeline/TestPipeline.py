import json
from pathlib import Path
import tempfile
import unittest

from . import Read, Trial
from .. import Replay
from ..TestArrival import line
from ..TestCohort import CMD, fixture


def capture():
    lines = fixture("03").replace(CMD, CMD+Read.FLAG).splitlines()
    lines.insert(-3, line(6020, "LogSlate: Slate User Destroyed."))
    lines.insert(-2, line(7000, "LogExit: Preparing to exit."))
    for i in [1, 2, 3, 4, 32, 64, 96, 128, 160, 192, 224, 241, 241]:
        phase = "sample" if i < 241 else "engine" if "phase=final" in lines[-3] else "final"
        offset = 1000000+20000*i+(10000 if phase == "engine" else 0)
        lines.insert(-2, line(7001, f"LogTemp: Display: GENESIS_PIPELINE phase={phase} tick={i} "
                               f"us={offset} file=5 requests=-1 runtime={300+i} "
                               "graphics=40 compute=225 precached=2"))
    lines.insert(-2, line(7001, "LogTemp: Display: GENESIS_PIPELINE end_us=6830000 count=13"))
    return lines


class Pipeline(unittest.TestCase):
    def test_bounded_and_sanitized(self):
        result = Read.scan(capture())
        self.assertEqual(result["final_to_engine_ms"], 10)
        self.assertEqual(result["engine_to_pre_exit_ms"], 1000)
        self.assertEqual(result["shutdown_log_ms"], 1500)
        self.assertEqual(len(result["readings"]), 13)
        self.assertIsNone(result["readings"][-1]["active_requests"])
        self.assertEqual(result["readings"][-1]["file_tasks"], 5)
        self.assertEqual(result["qualification"], "NOT RUN")
        for token in ("REDACT", "PRIVATE", "12345678", "UserDir", "ThirdPerson"):
            self.assertNotIn(token, json.dumps(result))
        active = Read.scan(s.replace("requests=-1", "requests=0") for s in capture())
        self.assertEqual(active["readings"][0]["active_requests"], 0)

    def test_mixed_commands_and_receipts(self):
        for old, new in ((" -PipelineAudit", ""), (" -PipelineAudit", " -PipelineAudit -PipelineAudit"),
                         ("-MeadowAudit", "-GroundAudit"), ("Development", "Shipping"), ("count=13", "count=14"),
                         ("phase=final", "phase=sample"), ("phase=engine", "phase=final"),
                         ("tick=32 ", "tick=31 "), ("us=1640000", "us=1211"),
                         ("requests=-1", "requests=-2"), ("file=5", "file=4294967295"),
                         ("runtime=332", "runtime=199"), ("6830000", "5840000"), ("6830000", "9999999"),
                         ("LogSlate: Slate User Destroyed.", "MISSING"), ("Preparing to exit.", "MISSING"),
                         ("GENESIS_PIPELINE end", "GENESIS_PIPELINE INVALID end")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                Read.scan(s.replace(old, new) for s in capture())
        with self.assertRaises(Replay.Deferred):
            Read.scan(["GENESIS_REVIEW YIELD"])

    def test_out_of_band_or_duplicated(self):
        original = capture()
        record = next(i for i, s in enumerate(original) if "GENESIS_PIPELINE phase" in s)
        for dest in (0, record+1, len(original)-1):
            altered = original.copy()
            altered.insert(dest, original[record])
            with self.assertRaises(ValueError):
                Read.scan(altered)
        with self.assertRaises(ValueError):
            Read.scan(original[:record]+original[record+1:])

    def test_ordinary_reader_refuses_diagnostic(self):
        for remove in ("", Read.FLAG):
            with self.assertRaises(ValueError):
                Replay.scan(s.replace(remove, "") for s in capture())

    def test_fail_closed_on_different_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            (base / Trial.SOURCE).mkdir(parents=True)
            for src in Trial.PINS:
                (base / src).write_text("changed\n")
            with self.assertRaises(ValueError):
                Trial.generate(base)
            self.assertEqual((base / Trial.MOD).read_text(), "changed\n")
            self.assertFalse((base / Trial.HEADER).exists())

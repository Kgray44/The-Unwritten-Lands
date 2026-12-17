"""Small in-memory fixtures. No editor, writable evidence or game install required."""
import io
import json
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from . import Wake


def fixture():
    command = '-ExecCmds="py CreekReview.py" ' + " ".join(Wake.FLAGS)
    key = "A" * 32
    log = [
        "LogInit: Command Line: " + command,
        "LogWorld: Bringing World /World/UEDPIE_0_L_Windward.L_Windward up for play (max tick rate 60)",
        "GENESIS_RILL recipe (1166, 512.0, 84.0, 3)",
        "GENESIS_RILL reverse=15 width_cm=150..550",
        "GENESIS_BED digest=" + "e"*64,
        "GENESIS_WAKE return_cm_s=-50.991",
        f'Metadata set : csvid="{key}"',
        "Capture started. CSV ID: " + key,
    ]
    events = [""] * 1071

    def event(frame, cmd):
        events[frame] = f"Cmd: {cmd}##{frame/100:.3f}"
        log.append(f'CSVEvent "Cmd: {cmd}" [Frame {frame}]')

    for case, frame in zip(("down", "up", "return"), (200, 555, 910)):
        flow = -23.0 if case == "return" else 23.0
        log.append(f"GENESIS_WAKE case={case} depth=24 velocity=<Struct 'Vector' (0xABCDE) "
                   f"{{x: {flow}, y: -47.1, z: 0.5}}>")
        event(frame, "Input.+key W")
        log.extend(["GENESIS_FOOTFALL emitted=17 speed=95.0", "GENESIS_RING x_cm=10.5 depth_cm=24.5"])
        event(frame+18, "Input.-key W")
        for i, elapsed in enumerate((.24, .40, .60, .87)):
            log.append(f"GENESIS_WAKE case={case} sample={i} step_s={elapsed:.3f}")
    event(1070, "CsvProfile STOP")
    log.extend(['Metadata set : csvmaxfilebytesreached="0"', "Capture Ended. Writing CSV to file : fixture",
                "LogCsvProfiler: Display:   Frames : 1071", "GENESIS_WAKE PASS timing route",
                "LogExit: Exiting.", "Log file closed, fixture"])
    header = "EVENTS,FrameTime"
    profile = [header, *(entry+",10" for entry in events), header,
               f"[HasHeaderRowAtEnd],1,[csvid],{key},[csvmaxfilebytesreached],0,[commandline],{command}"]
    return "\n".join(log), "\n".join(profile)


def run_check(log, profile):
    files = {Path("log"): log, Path("profile"): profile}
    with patch.object(Path, "open", lambda p, **kw: io.StringIO(files[p])), \
            patch.object(Path, "stat", lambda p: SimpleNamespace(st_size=len(files[p]))):
        return Wake.check("log", "profile")


class WakeTests(unittest.TestCase):
    def setUp(self):
        self.log, self.profile = fixture()

    def test_private_binding_and_windows(self):
        summary = run_check(self.log, self.profile)
        self.assertEqual(summary["pacing"]["n"], 1061)
        self.assertEqual([p["window"]["n"] for p in summary["phases"]], [155]*3)
        self.assertEqual([p["press_raw"] for p in summary["phases"]], [200, 555, 910])
        self.assertFalse(summary["counters"]["GPUTime"]["present"])
        for secret in ("A"*32, "0xABCDE", "execCmds", "fixture"):
            self.assertNotIn(secret.lower(), json.dumps(summary).lower())

    def reject(self, before, after, csv=False):
        original = self.profile if csv else self.log
        self.assertIn(before, original)
        modified = original.replace(before, after, 1)
        with self.subTest(before=before, after=after), self.assertRaises(ValueError):
            run_check(self.log, modified) if csv else run_check(modified, self.profile)

    def test_shots_and_route_flags(self):
        for csv in (True, False):
            for flag in Wake.FLAGS:
                self.reject(flag, flag + "Extra", csv)
            for extra in ("-CoastShots", "-WakeTrial", "-WakeSide", "-PairAudit", "-GroundImmediate", "-ArrivalBoth",
                          "-StepReview", "-CompareJet", "-Other=-StepReviewExtra", "-CompareJet=1"):
                self.reject("-wakeprofile", "-wakeprofile "+extra, csv)
        self.reject("Cmd: Input.+key W", "Cmd: Shot##1.900;Cmd: Input.+key W", True)
        for problem in ("Tracing Screenshot", "GENESIS_REVIEW YIELD", "GENESIS_RILL DEFER player",
                        "LogPython: Error: failure", "Ensure condition failed", "Fatal error",
                        "GENESIS_GROUND_COST", "GENESIS_ARRIVAL"):
            self.reject("LogInit:", problem+"\nLogInit:")

    def test_closure_and_phases(self):
        for before, after in (("UEDPIE_0_L_Windward", "Other"), ("1166", "1167"),
                              ("case=up", "case=return"), ("emitted=17", "emitted=0"),
                              ("GENESIS_RING", "missing"), ("speed=95.0", "speed=nan"),
                              ("x: -23.0", "x: 23.0"), ("emitted=17", "emitted=53"),
                              ("sample=2", "sample=3"), ("step_s=0.600", "step_s=0.1"),
                              ("PASS timing", "PASS motion"), ("LogExit:", "missing"),
                              ("Log file closed,", ""), ("Frames : 1071", "Frames : 1070")):
            self.reject(before, after)
        with self.assertRaises(ValueError):
            run_check(self.log+"\nsecond log", self.profile)

    def test_csv_identity_events_duration_and_trim(self):
        self.reject("[Frame 200]", "[Frame 201]")
        self.reject("[csvid],"+"A"*32, "[csvid],"+"B"*32, True)
        self.reject("csvmaxfilebytesreached],0", "csvmaxfilebytesreached],1", True)
        self.reject("Input.+key W", "Input.+key S", True)
        self.reject("##2.180", "##2.300", True)
        self.reject("##2.180", "##nan", True)
        self.reject("##2.000", "##2.400", True)
        self.reject("##2.180", "##2.180;Cmd: Input.-key W##2.180", True)
        self.reject(",10\n", ",nan\n", True)
        self.reject("Cmd: CsvProfile STOP", "missing", True)


if __name__ == "__main__":
    unittest.main()

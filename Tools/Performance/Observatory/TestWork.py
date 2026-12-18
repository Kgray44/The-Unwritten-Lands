"""Process-level diagnostic fixtures without an engine or benchmark archive."""
import copy
from contextlib import redirect_stderr
from hashlib import sha256
from io import StringIO
import json
import subprocess
import unittest
from unittest.mock import patch

from . import WorkReceipt as W, WorkTrial
from ..Atmosphere import Opening


def fixture():
    command = Opening.WREN_FLAGS.replace("PORT", "6327")+" -SettlePair -WorkAudit"
    header = ["EVENTS", *W.COLUMNS]
    rows = [["private", str(i+1), *map(str, ([25000, 100000, 20000] if i else [0, 0, 0])),
             "4", "6", "1", "2"] for i in range(30)]
    log = "\n".join(["Capture started. CSV ID: private", "GENESIS_WORK begin clock=thread100ns trim=5",
                     "Capture Stop requested", "GENESIS_WORK complete raw=30 wall=725000 user=2900000 "
                     "kernel=580000 moves=120 steps=180 zero=30 displays=60", "Log file closed,"])
    report = dict(raw=30, phases={name: dict(begin_raw=5*(i+1), end_exclusive=5*(i+2))
                                for i, name in enumerate(Opening.LABELS)})
    return command, log, header, rows, report


class Work(unittest.TestCase):
    def test_exact_trial_patch(self):
        diff = WorkTrial.patch()
        source = (WorkTrial.ViewTrial.ROOT / WorkTrial.WARDROBE).read_text(encoding="utf8")
        if "Input.Shirt || Input.Boots" in source:
            floor = ",SeatZ" if "bHidden),SeatZ);" in source else ""
            expected = ("3e8038465af374c249a245dc62874ca2d3368f284ae130f91dc46195971f64b8" if floor else
                        "1f8bfa0869c3032b758ff410469dd5c6073d1dca455e0b6234ae2ec147e74603")
            result = WorkTrial.generate(WorkTrial.WARDROBE, source)
            twist = " || Radians!=LastTwist" if "Radians!=LastTwist" in source else ""
            if twist:
                expected = "41654adda27244ea5ff7ebcb1a462bea4b1499b6e5681c4afccd8db3143cfe7a"
            self.assertIn(f"if (bVisible && (Input.Shirt || Input.Boots{twist})) Display(Mesh,0.,false);", result)
            visibility = "!(bLocal && bHidden)"
            if "const bool ShadowHere=" in source:
                visibility = "ShadowHere || " + visibility
                expected = "9abe371624a4b3eea970a9ea71878554d51cd60b34498a826a0a5f6ca68fe80b"
            call = f"M.Move(*Body.Get(),*Cloak,Layer,Delta,{visibility}{floor});"
            self.assertIn("MovedSteps="+call, result)
            self.assertIn("ClothSteps+="+call, result)
            self.assertEqual(result.count("FClothWindow::Displayed();"), 1)
        elif "WandererTunic" in source:
            expected = "c0b7f87ca99758626f1e2c82ac532d937695818a709fb4d58a429c41ef3df045"
        else:
            expected = "a50a9a680d2e5a27523301fa09d91aa7bc1da30eee5221fbd8ea637301e52f42"
        self.assertEqual(sha256(diff.encode()).hexdigest(), expected)
        self.assertEqual(diff.count("--- a/"), 2)
        self.assertIn("FClothWindow::Add", diff)
        self.assertIn("FClothWindow::Displayed()", diff)
        self.assertEqual(diff.count("+    const int32 MovedSteps=M.Move("), 1)
        self.assertLess(diff.index("WorkAudit.Unregister()"), diff.index("if (!Capture) return"))
        for path in WorkTrial.PINS:
            with self.assertRaises(ValueError):
                WorkTrial.generate(path, "different")
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"], input=diff.encode(),
                       cwd=WorkTrial.ViewTrial.ROOT, timeout=15, check=True)

    def test_only_the_settled_wren_diagnostic(self):
        cmd = fixture()[0]
        Opening.wren_control(W.control(cmd, True), settled=True)
        for line in (cmd+" -WorkAudit", cmd.replace("-WorkAudit", "-workaudit"), cmd+" -PairTrace",
                     cmd.replace("-SettlePair ", ""), cmd.replace("-WorkAudit", "-WorkAudit=0")):
            with self.assertRaises(ValueError):
                Opening.wren_control(W.control(line, True), settled=True)
        with self.assertRaises(ValueError):
            W.control(cmd, False)
        for wren, settled in ((True, False), (False, False)):
            with self.assertRaises(ValueError):
                Opening.check(None, None, wren=wren, settled=settled, work_audit=True)

    def test_retained_and_phase_totals(self):
        _, log, h, rows, report = fixture()
        out = W.verify(log, h, rows, report, True)
        w = out["retained"]
        self.assertEqual(w["steps"], 120)
        self.assertEqual(w["moves"], 80)
        self.assertEqual(w["no_step_moves"], 20)
        self.assertEqual(w["display_calls"], 40)
        self.assertEqual(w["gt_cpu_ms_per_interval"], 12.)
        self.assertEqual(w["gt_cpu_ms_per_callback_s"], 480.)
        self.assertEqual(w["steps_per_callback_s"], 240.)
        self.assertEqual(sum(k["steps"] for k in out["phases"].values()), w["steps"])
        self.assertIsNone(w["cloth_cpu_ms"])
        self.assertNotIn("private", json.dumps(out))
        self.assertIsNone(W.verify("ordinary", ["EVENTS"], [], {}, False))
        for enabled in ((log, ["EVENTS"]), ("ordinary", h), (log, h)):
            with self.assertRaises(ValueError):
                W.verify(*enabled, rows, report, False)

    def test_private_inputs_stay_out_of_error_output(self):
        for reason in (ValueError("private-value"), OSError("private-file")):
            err = StringIO()
            with patch.object(Opening, "check", side_effect=reason), redirect_stderr(err), self.assertRaises(SystemExit):
                W.main(["private-log", "private-profile"])
            self.assertNotIn("private-", err.getvalue())
            self.assertIn("unsupported game-thread diagnostic", err.getvalue())

    def test_zero_step_display_only_with_tunic_path(self):
        _, log, h, rows, report = fixture()
        rows[5][8] = "4"
        log = log.replace("displays=60", "displays=62")
        with self.assertRaises(ValueError):
            W.verify(log, h, rows, report, True)
        h.append("GameThread/WandererTunic")
        for row in rows:
            row.append(".2")
        self.assertEqual(W.verify(log, h, rows, report, True)["retained"]["display_calls"], 42)
        rows[5][8] = "5"
        with self.assertRaises(ValueError):
            W.verify(log.replace("displays=62", "displays=63"), h, rows, report, True)

    def test_boot_contact_can_display_without_a_solve(self):
        # Fit.Pose enters the Tunic scope before checking for a usable shirt.
        # A zero reading cannot distinguish boots alone from a fitted tunic.
        _, log, h, rows, report = fixture()
        rows[5][6:9] = ["0", "4", "4"]  # steps, no-step moves, actual displays
        log = log.replace("steps=180 zero=30 displays=60", "steps=174 zero=33 displays=62")
        with self.assertRaises(ValueError):
            W.verify(log, h, rows, report, True)
        h.append("GameThread/WandererTunic")
        for row in rows:
            row.append("0")
        block = W.verify(log, h, rows, report, True)["phases"]["sprint"]
        self.assertEqual((block["moves"], block["steps"], block["no_step_moves"], block["display_calls"]),
                         (20, 24, 8, 12))

    def test_coarse_clock_and_corruption(self):
        _, log, h, rows, report = fixture()
        rows[6][3:5] = ["0", "0"]
        rows[7][3:5] = ["200000", "40000"]
        self.assertEqual(W.verify(log, h, rows, report, True)["retained"]["zero_cpu_deltas"], 1)
        for row, col, value in ((0, 2, "1"), (1, 2, "0"), (9, 2, "inf"), (4, 3, "-1"),
                                (0, 1, "1.00000000000000001"), (0, 3, "-1e-400"), (1, 2, "025000"),
                                (1, 1, "3"), (8, 6, "0"), (9, 6, "31"), (7, 8, "4"),
                                (20, 7, "1.5"), (9, 4, "0"), (17, 7, "nan")):
            bad = copy.deepcopy(rows)
            bad[row][col] = value
            with self.subTest(row=row, col=col), self.assertRaises(ValueError):
                W.verify(log, h, bad, report, True)
        for wrong in (log+"\nGENESIS_WORK repeated", log.replace("wall=725000", "wall=725001"),
                      log.replace("raw=30", "raw=29"), log+"\n-PairTrace"):
            with self.assertRaises(ValueError):
                W.verify(wrong, h, rows, report, True)
        for bad in (h[:-1], h+[h[3]], h+["ULWorkOther"]):
            with self.assertRaises(ValueError):
                W.verify(log, bad, rows, report, True)
        report["phases"]["released"]["begin_raw"] += 1
        with self.assertRaises(ValueError):
            W.verify(log, h, rows, report, True)

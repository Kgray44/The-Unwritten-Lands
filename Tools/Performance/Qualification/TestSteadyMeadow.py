"""Exercise a log-prefix wrap, reversed no-op and both end states."""
import unittest
from pathlib import Path

from . import Capture, MeadowPulse as m, SteadyMeadow as s
from ..Atmosphere import Opening


def fixture(order):
    reverse = order == "reverse"
    def prefix(i):
        return f"[2026.12.17-10.00.00:000][{(950+i)%1000:3d}]"
    lines = [prefix(0)+"LogCsvProfiler: Display: Capture Starting", "Capture started. CSV ID: fixture"]
    for i, at in enumerate((25, 125, 225, 325)):
        lines.append(prefix(at)+f"LogPython: GENESIS_MEADOW_PULSE age={at*.02:.4f} "
                     f"visible={int(bool(i%2) != reverse)} batches=103 patches=8269")
        if not i:
            for j in (119, 121):
                lines.append(prefix(j)+"LogTemp: Display: GENESIS_FACE settled=3 air=2.800 swell=1.880")
    lines.extend([prefix(424)+'LogCsvProfiler: Display: CSVEvent "Cmd: CsvProfile STOP" [Frame 424]',
                  prefix(424)+"LogPython: GENESIS_MEADOW_STEADY PASS wind=17.709 restored",
                  prefix(425)+"LogCsvProfiler: Display: Capture Ending"])
    text = "\n".join(lines)
    header = ["EVENTS", *m.COUNTERS, m.ADDED, m.REMOVED, *m.POSE]
    rows = []
    shown = True
    for i in range(425):
        row = {key: "1" for key in header}
        row["EVENTS"] = "Cmd: CsvProfile STOP##8.500000" if i == 424 else ""
        row["FrameTime"] = "20"
        row[m.ADDED] = row[m.REMOVED] = "0"
        if i in (26, 126, 226, 326) and not (reverse and i == 26):
            shown = not shown
            row[m.ADDED if shown else m.REMOVED] = "8269" if shown else "8270"
        row[m.DYNAMIC] = "32819" if shown else "24550"
        row.update(zip(m.POSE[3:], "100001"))
        rows.append([row[name] for name in header])
    return text, header, rows


def replay(order, text, header, rows):
    cmd = "-MeadowPulse -SteadyMeadow" + (" -ReverseMeadow" if order == "reverse" else "")
    edges = m.receipts(cmd, text, dict(host=48, peer=55), order)
    return s.analyze(text, edges, header, rows, [(424, "CsvProfile STOP")], order)


class Steady(unittest.TestCase):
    def test_direct_reverse_and_unobserved_restoration(self):
        for order in ("direct", "reverse"):
            text, header, rows = fixture(order)
            result = replay(order, text, header, rows)
            self.assertTrue(result["game_thread_restored"])
            self.assertFalse(result["rendered_restoration_verified"])
            self.assertEqual(result["ended_visible_in_counts"], order == "direct")
            self.assertEqual([e["observed_raw"] for e in result["switches"]],
                             [26 if order == "direct" else None, 126, 226, 326])
            self.assertEqual([w["after_both_settled"] for w in result["windows"]], [False, True, True, True])
            self.assertEqual(result["windows"][-1]["kept"], 83)
            self.assertIsNone(result["peer_pose"])

    def test_reject_crossed_order_wrong_age_stop_and_missing_restore(self):
        text, h, rows = fixture("direct")
        with self.assertRaises(ValueError):
            replay("reverse", text, h, rows)
        for old, new in (("age=0.5000", "age=0.7000"), ("17.709", "17.799"), ("restored", "missing"),
                         ("[374]LogCsv", "[373]LogCsv"), ("[375]", "[376]"), ("settled", "else")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                replay("direct", text.replace(old, new, 1), h, rows)

    def test_reject_motion_unrecorded_steps_and_unexpected_input(self):
        for i, key, value in ((0, "View/UpZ", "-1"), (26, m.ADDED, "8269"), (121, "EVENTS", "Cmd: Input.-key Y"),
                              (126, m.DYNAMIC, "32819"), (126, m.REMOVED, "8268"), (424, m.DYNAMIC, "32819"),
                              (424, "EVENTS", "Cmd: CsvProfile STOP##9.000000"), (225, "GPUTime", "nan")):
            text, h, rows = fixture("reverse")
            rows[i][h.index(key)] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                replay("reverse", text, h, rows)

    def test_control_binding(self):
        Capture.check_steady("-SteadyMeadow", "direct")
        Capture.check_steady("-ReverseMeadow -SteadyMeadow", "reverse")
        for cmd in ("-steadymeadow", "-ReverseMeadow", "-SteadyMeadow -ReverseMeadow",
                    "-Other=-SteadyMeadow", "-SteadyMeadow -SteadyMeadow"):
            with self.assertRaises(ValueError):
                Capture.check_steady(cmd, "direct")
        with self.assertRaises(ValueError):
            Capture.exclude_staging("-SteadyMeadow", steady="direct")
        for extra in ({}, dict(meadow_pulse=True), dict(field_grass=True, drift_probe=True, outlet_saved=True)):
            with self.assertRaises(ValueError):
                Opening.check(Path("unused"), Path("unused"), steady="direct", **extra)

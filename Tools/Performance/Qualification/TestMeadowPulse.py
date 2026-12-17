import unittest
from pathlib import Path

from . import Capture, MeadowPulse as m
from ..Atmosphere import Opening


def fixture():
    prefix = "[2026.12.17-10.00.00:000]"
    lines = [prefix+"[ 10]LogCsvProfiler: Display: Capture Starting", "Capture started. CSV ID: fixture"]
    for i, (at, age) in enumerate(zip((145, 235, 333, 425), (3.31, 5.32, 7.61, 9.61))):
        lines.append(prefix+f"[{at}]LogPython: GENESIS_MEADOW_PULSE age={age:.4f} visible={i%2} batches=103 patches=8269")
    lines.extend(['CSVEvent "Cmd: CsvProfile STOP"', prefix+"[549]LogCsvProfiler: Display: Capture Ending"])
    return "\n".join(lines)


def edges(text=None, flag="-MeadowPulse"):
    return m.receipts(flag, text or fixture(), dict(host=48, peer=55))


def scene():
    positions = dict(command_anchors=12, prefix_minus_raw=10)
    header = [*m.COUNTERS, m.ADDED, m.REMOVED, *m.POSE]
    rows = []
    for i in range(539):
        row = {name: "1" for name in header}
        row[m.DYNAMIC] = "24550" if 136 <= i < 226 or 324 <= i < 416 else "32819"
        row[m.ADDED] = "8269" if i in (226, 416) else "0"
        row[m.REMOVED] = "8270" if i in (136, 324) else "0"
        row["View/PosX"] = str(min(i, 110))
        for name, value in zip(m.POSE[3:], "100001"):
            row[name] = value
        rows.append([row[name] for name in header])
    anchors = [(i, None) for i in (0, 89, 214, 345, 538)]
    return edges(), positions, header, rows, anchors


class Visibility(unittest.TestCase):
    def test_ordinary_routes_exclude_pulses(self):
        for flag in ("-MeadowPulse", "-meadowpulse", "-Other=-MeadowPulse", m.TAG,
                     "-SteadyMeadow", "-ReverseMeadow", "GENESIS_MEADOW_STEADY"):
            with self.assertRaises(ValueError):
                Capture.exclude_staging(flag)
        with self.assertRaises(ValueError):
            Capture.exclude_staging("-MeadowPulse -SteadyMeadow", meadow_pulse=True)
        for opts in ({}, {"drift_probe": True, "outlet_saved": True, "field_grass": True}):
            with self.assertRaises(ValueError):
                Opening.check(Path("unused"), Path("unused"), meadow_pulse=True, **opts)

    def test_switches_and_receipts(self):
        for flag in ("", "-Other=-MeadowPulse", "-meadowpulse", "-MeadowPulse -MeadowPulse"):
            with self.assertRaises(ValueError):
                edges(flag=flag)
        for old, new in (("patches=8269", "patches=8270"), ("batches=103", "batches=105"),
                         ("3.3100", "3.0000"), ("visible=1", "visible=0"), ("PULSE", "missing"),
                         ("Capture Starting", "Started"), ("[145]", "[BAD]")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                edges(fixture().replace(old, new, 1))
        with self.assertRaises(ValueError):
            edges(fixture()+"\n"+m.TAG)

    def test_projection_and_empty_guarded_interval(self):
        e, pos, h, rows, anchors = scene()
        rows[160][h.index("GPUTime")] = ""
        rows[161][h.index("GPUTime")] = "0"
        result = m.analyze(e, pos, h, rows, anchors)
        self.assertFalse(result["gameplay_baseline"])
        self.assertEqual([s["observed_raw"] for s in result["switches"]], [136, 226, 324, 416])
        self.assertEqual([w["kept"] for w in result["windows"]], [10, 62, 0, 82, 5, 55, 102])
        self.assertIsNone(result["windows"][2]["counters"])
        timing = result["windows"][1]["counters"]["GPUTime"]
        self.assertEqual((timing["zeros"], timing["missing"], timing["reported"]["n"]), (1, 1, 61))
        for wrong in (None, dict(pos, prefix_minus_raw=11), dict(pos, command_anchors=11)):
            with self.assertRaises(ValueError):
                m.analyze(e, wrong, h, rows, anchors)
        with self.assertRaises(ValueError):
            m.analyze(e, pos, h, rows[:-1], anchors)

    def test_nonunique_or_missing_evidence(self):
        for i, key, value in ((136, m.REMOVED, "8268"), (226, m.ADDED, "0"), (227, m.ADDED, "8269"),
                              (232, m.DYNAMIC, "24550"), (332, m.DYNAMIC, ""), (410, "View/UpZ", "0"),
                              (238, "View/PosY", "-1"), (510, "GPUTime", "nan"), (157, "GPU/Basepass", "-1")):
            e, pos, h, rows, anchors = scene()
            rows[i][h.index(key)] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                m.analyze(e, pos, h, rows, anchors)
        with self.assertRaises(ValueError):
            m.analyze(e, pos, h + ["GPU/Basepass"], rows, anchors)

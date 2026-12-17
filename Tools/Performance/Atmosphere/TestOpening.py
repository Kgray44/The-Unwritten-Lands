"""Timing scope, event order, coverage and route rejection tests."""
from pathlib import Path
import unittest
from unittest.mock import patch

from . import Opening as op


def capture():
    header = ["EVENTS", "FrameTime", "GPU/VolumetricCloudShadow", "GPUMem/LocalUsedMB",
              "GPUMem/LocalBudgetMB", "PSO/PSOMisses"]
    rows = [["", "100" if i < 8 else "20", "0" if i == 6 else ".75", "85", "100", "0"]
            for i in range(568)]
    records = []
    for group, i, t in (([0], 0, .01), (range(1, 5), 68, 2.), (range(5, 9), 208, 4.8),
                        (range(9, 11), 358, 7.8), ([11], 567, 12.)):
        events = []
        for j in group:
            records.append((i, op.CMD[j]))
            events.append(f"Cmd: {op.CMD[j]}##{t:.6f}")
        rows[i][0] = ";".join(events)
    rows[5][4] = "0"
    rows[7][5] = "2"
    return header, rows, records


class TestOpening(unittest.TestCase):
    def test_original_and_retained(self):
        data = op.analyze(*capture())
        self.assertEqual(data["raw_opening"]["pacing"]["n"], 8)
        retained = data["trimmed_opening"]
        self.assertEqual(retained["pacing"]["n"], 3)
        self.assertEqual(retained["usage_pct"]["n"], 2)
        self.assertEqual(retained["min_spare_mib"], 15)
        self.assertEqual(retained["counters"]["PSO/PSOMisses"]["sum"], 2)
        scope = retained["counters"]["GPU/VolumetricCloudShadow"]
        self.assertEqual((scope["zero"], scope["reported"]["n"], scope["positive"]["n"]), (1, 3, 2))
        self.assertNotIn("GPUTime", retained["counters"])
        lengths = [w["pacing"]["n"] for w in data["phases"].values()]
        self.assertEqual(lengths, [63, 140, 150, 205])
        self.assertEqual(sum(lengths), data["whole"]["pacing"]["n"])

    def test_short_opening_is_not_a_trimmed_stall(self):
        h, rows, events = capture()
        rows[1][1] = "33.3"
        result = op.analyze(h, rows, events)
        self.assertIsNone(result["trimmed_opening"])
        self.assertEqual(result["raw_opening"]["end_exclusive"], 1)
        self.assertEqual(result["phases"]["sprint"]["pacing"]["over_33_3_ms"], 3)

    def test_first_second_excludes_commands_and_preserves_hitches(self):
        h, rows, events = capture()
        h.append("Exclusive/GameThread/UI")
        rows[68][1] = "42"
        rows[70][1] = "51"
        rows[71][1] = "45"
        rows[70].append("12")
        rows[116][1] = "43"
        result = op.analyze(h, rows, events)["after_release"]
        self.assertEqual((result["begin_raw"], result["end_exclusive"]), (69, 117))
        self.assertEqual([s["row"] for s in result["slow"]], [70, 71, 116])
        self.assertEqual(result["slow"][-1]["through_ms"], 1039)
        self.assertEqual(result["slow"][0]["samples"][h[-1]], 12)
        self.assertIsNone(result["slow"][1]["samples"][h[-1]])
        self.assertNotIn("EVENTS", result["slow"][0]["samples"])

    def test_never_borrow_wind_change_or_invent_waits(self):
        h, rows, events = capture()
        for row in rows[69:208]:
            row[1] = "5"
        self.assertIsNone(op.analyze(h, rows, events)["after_release"])
        rows[207][1] = "310"
        result = op.analyze(h, rows, events)["after_release"]
        self.assertEqual(result["end_exclusive"], 208)
        self.assertNotIn("Exclusive/GameThread/EventWait", result["slow"][0]["samples"])

    def test_peak_neighbors_exclude_trim_and_commands(self):
        h, rows, events = capture()
        for i, indices in ((5, [5, 6, 7]), (220, list(range(218, 223))), (562, [560, 561, 562])):
            rows[i][1] = "180"
            peak = op.analyze(h, rows, events)["worst_context"]
            self.assertEqual([v["row"] for v in peak], indices)
            self.assertTrue(all("EVENTS" not in v["samples"] for v in peak))
            rows[i][1] = "20"

    def test_hitch_cohorts_separate_zeros_and_missing_readings(self):
        h, rows, events = capture()
        h += ["CPUUsage_Idle", "GPU/Basepass", "GPU/NaniteBasePass"]
        rows[5].extend(["0", ".45", "1.7"])
        rows[6].extend([".75", "0", "1.2"])
        rows[8].extend(["1", ".4", "1"])
        rows[8][1] = "33.3"
        result = op.analyze(h, rows, events)
        slow = result["over_33_3_ms"]
        self.assertEqual((slow["n"], slow["first_raw"], slow["last_raw"]), (3, 5, 7))
        idle = slow["counters"]["CPUUsage_Idle"]
        self.assertEqual((idle["positive_below_one"], idle["zero"], idle["blank"]), (1, 1, 1))
        self.assertEqual(slow["counters"]["GPU/Basepass"]["positive"]["median"], .45)
        self.assertEqual(slow["counters"]["GPU/NaniteBasePass"]["reported"]["median"], 1.45)
        self.assertEqual(result["at_or_below_33_3_ms"]["first_raw"], 8)
        for row in rows:
            row[1] = "20"
        self.assertIsNone(op.analyze(h, rows, events)["over_33_3_ms"])

    def test_late_duplicate_draws_never_overwrite_valid_timings(self):
        h, rows, events = capture()
        h.extend(["DrawCall/Basepass", "GPU/Basepass", "DrawCall/Basepass"])
        rows[5].extend(["123", ".4", "87"])
        result = op.analyze(h, rows, events)
        self.assertEqual(result["ambiguous_columns"], ["DrawCall/Basepass"])
        counters = result["over_33_3_ms"]["counters"]
        self.assertNotIn("DrawCall/Basepass", counters)
        self.assertEqual(counters["GPU/Basepass"]["reported"]["median"], .4)
        with self.assertRaises(ValueError):
            op.analyze(h + ["GPU/Basepass"], rows, events)

    def test_reject_drift_and_faults(self):
        for index, column, value in ((68, 0, ""), (0, 0, "Cmd: Input.-key Four##2.4"),
                                     (567, 0, "Cmd: CsvProfile STOP##nan"), (10, 1, "0"),
                                     (510, 2, "nan"), (60, 5, "-1")):
            h, rows, events = capture()
            rows[index][column] = value
            with self.subTest(value=value), self.assertRaises(ValueError):
                op.analyze(h, rows, events)
        h, rows, events = capture()
        with self.assertRaises(ValueError):
            op.analyze(h, rows, [(1, events[0][1])] + events[1:])
        with self.assertRaises(ValueError):
            op.analyze(h + [h[2]], rows, events)

    def test_route_id_and_controls(self):
        h, rows, events = capture()
        log = ("LogInit: Command Line: " + " ".join(sorted(op.REQUIRED)) + "\n"
               "GENESIS_FACE selected=3\nGENESIS_RUNOFF_PAIR PASS\nLogCsvProfiler: Display: Frames : 568\n")
        log += "\n".join(f'CSVEvent "Cmd: {k}" [Frame {i}]' for i, k in events)
        scene = dict(quality_groups=[2]*5, creek=dict(nodes=152, midpoints=133))
        with patch.object(op.Pair, "evidence", return_value=("ID", scene)), \
             patch.object(op.Capture, "read_csv", return_value=(h, rows, op.FLAGS)) as reader, \
             patch.object(Path, "read_text", return_value=log) as source:
            report = op.check(Path("fixture"), Path("profile"))
            reader.assert_called_once_with(Path("profile"), expected_id="ID")
            self.assertEqual(report["raw"], 568)
            reader.return_value = (h, rows, op.FLAGS | {"NoCloudShadow"})
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"))
            reader.return_value = (h, rows, op.FLAGS)
            for arg in ("-CloudBudget", "-NoCloudShadow", "-ChannelVerify", "-ClearTrial"):
                source.return_value = log.replace("Line: ", "Line: " + arg + " ")
                with self.assertRaises(ValueError):
                    op.check(Path("fixture"), Path("profile"))


if __name__ == "__main__":
    unittest.main()

"""Timing scope, event order, coverage and route rejection tests."""
import json
from pathlib import Path
import unittest
from unittest.mock import ANY, patch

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
    def test_common_sprint_excludes_trim_and_release(self):
        h, rows, records = capture()
        h.extend(["Ticks/VolumetricCloud", "GPU/PostProcessing"])
        for i, r in enumerate(rows):
            r.extend(["2", "0" if i == 12 else "" if i == 18 else ".3" if 5 <= i < 19 else "99"])
        prefix = op.analyze(h, rows, records)["first_14_sprint"]
        self.assertEqual((prefix["begin_raw"], prefix["end_exclusive"]), (5, 19))
        self.assertEqual(prefix["pacing"]["n"], 14)
        post = prefix["counters"]["GPU/PostProcessing"]
        self.assertEqual((post["zero"], post["blank"], post["positive"]["maximum"]), (1, 1, .3))
        self.assertNotIn("GPU/SlateUI", prefix["counters"])
        rows[19][0], rows[68][0] = rows[68][0], ""
        records = [(19 if i == 68 else i, key) for i, key in records]
        self.assertEqual(op.analyze(h, rows, records)["first_14_sprint"], prefix)
        rows[18][0], rows[19][0] = rows[19][0], ""
        records = [(18 if i == 19 else i, key) for i, key in records]
        self.assertIsNone(op.analyze(h, rows, records)["first_14_sprint"])

    def test_reject_ambiguous_or_fractional_counts(self):
        for name in ("Ticks/VolumetricCloud", "RHI/PrimitivesDrawn"):
            h, rows, records = capture()
            h.append(name)
            for r in rows:
                r.append("1.5")
            with self.assertRaises(ValueError):
                op.analyze(h, rows, records)
            for r in rows:
                r[-1] = "1"
            with self.assertRaises(ValueError):
                op.analyze(h+[name], rows, records)

    def test_shifted_cloud_and_gpu_recovery(self):
        h, rows, events = capture()
        self.assertIsNone(op.analyze(h, rows, events)["opening_recovery"])
        h.extend(["GPUTime", "GPU/VolumetricCloud"])
        for i, r in enumerate(rows):
            r[1:3] = ["115" if i < 39 else "19", "69" if i < 35 else ".61"]
            r.extend(["145" if i < 37 else "15", "31" if i < 35 else ".5"])
        result = op.analyze(h, rows, events)["opening_recovery"]
        self.assertEqual(result["shadow_high_before_release"], 35)
        self.assertTrue(result["already_high_at_capture"])
        for key, raw in ((h[1], 39), (h[2], 35), ("GPUTime", 37), ("GPU/VolumetricCloud", 35)):
            self.assertEqual(result["signals"][key]["first_three_below_or_equal_raw"], raw)
        rows[38][-2], rows[39][-2] = "", "0"
        gpu = op.analyze(h, rows, events)["opening_recovery"]["signals"]["GPUTime"]
        self.assertEqual((gpu["first_three_below_or_equal_raw"], gpu["missing_or_zero"]), (40, 2))
        for r in rows[39:47]:
            r[-2] = "0"
        gpu = op.analyze(h, rows, events)["opening_recovery"]["signals"]["GPUTime"]
        self.assertIsNone(gpu["first_three_below_or_equal_raw"])

    def test_bursts_rank_by_excess_and_keep_numeric_context(self):
        h, rows, records = capture()
        h.extend(["Exclusive/GameThread/WorldTickMisc", "COUNTS/Exclusive/RenderThread/EventWait",
                  "RenderThreadTime", "PrivateNote"])
        for i, row in enumerate(rows):
            row[1] = "20"
            row.extend(["2", "" if i == 68 else "0", "9", "private"])
        for i in (4, 5, 562, 563):
            rows[i][1] = "90"
        for i in (67, 69, 73):
            rows[i][1] = "60"
        rows[69][1] = "63"
        report = op.analyze(h, rows, records)["hitch_bursts"]
        self.assertEqual((report["group_count"], report["slow_count"]), (3, 5))
        main, first, last = report["groups"]
        self.assertEqual((main["first_raw"], main["peak_raw"], main["last_raw"]), (67, 69, 73))
        self.assertEqual([r["row"] for r in main["context"]], list(range(65, 76)))
        self.assertEqual([r["row"] for r in first["context"]], [5, 6, 7])
        self.assertEqual([r["row"] for r in last["context"]], [560, 561, 562])
        before, cut = main["context"][2:4]
        self.assertEqual((before["phase"], cut["phase"]), ("sprint", "released"))
        self.assertEqual(before["samples"][h[-3]], 0)
        self.assertIsNone(cut["samples"][h[-3]])
        self.assertEqual(cut["samples"]["RenderThreadTime"], 9)
        for label in ("private", "cmd:", "events", "gputime"):
            self.assertNotIn(label, json.dumps(report, allow_nan=False).lower())

    def test_burst_limit_and_no_spurious_edge_groups(self):
        h, rows, events = capture()
        for row in rows[5:-5]:
            row[1] = "33.3"
        self.assertEqual(op.analyze(h, rows, events)["hitch_bursts"]["groups"], [])
        for i in range(10):
            rows[20+i*20][1] = str(40+i)
        report = op.analyze(h, rows, events)["hitch_bursts"]
        self.assertEqual((report["group_count"], report["omitted_groups"]), (10, 2))
        self.assertEqual([g["peak_raw"] for g in report["groups"]], list(range(200, 40, -20)))

    def test_wait_alignment_does_not_cross_an_input_or_the_cut(self):
        h, rows, records = capture()
        h.append("Exclusive/RenderThread/EventWait")
        for row in rows:
            row.append("0")
            row[1] = "20"
        for i in (4, 6, 67, len(rows)-6):
            rows[i][-1] = "5"
            rows[i+1][1] = "25"
        rows[11][-1] = ""
        rows[12][-1] = "4.999"
        rows[13][1] = "26"
        report = op.analyze(h, rows, records)["wait_neighbors"]
        all_rows = report["retained"]
        self.assertEqual((all_rows["rows"], all_rows["at_least_25"]), (558, 4))
        self.assertEqual(all_rows["budget_zero_at_least_25"], 1)
        self.assertNotIn("GameThread", all_rows["waits"])
        rt = all_rows["waits"]["RenderThread"]
        self.assertEqual(rt["missing"], 1)
        self.assertEqual(rt["under_5"]["following"], 1)
        self.assertEqual(rt["at_least_5"], {"n": 2, "same": 0, "following": 2, "below_then_slow": 2})
        sprint = report["phases"]["sprint"]
        self.assertEqual(sprint["waits"]["RenderThread"]["at_least_5"]["following"], 1)
        self.assertEqual(sum(v["rows"] for v in report["phases"].values()), 558)

    def test_field_control_requires_outlet(self):
        with self.assertRaises(ValueError):
            op.check(Path("unused"), Path("unused"), field_grass=True)

    def test_gpu_episode_can_end_before_frame_recovery(self):
        h, rows, records = capture()
        h.append("GPUTime")
        for i, row in enumerate(rows):
            row.append("77" if i < 7 else "50")
        episodes = op.analyze(h, rows, records)["cloud_episodes"]
        self.assertEqual(episodes["longest_gpu_over_50"]["end_exclusive"], 7)
        self.assertEqual(episodes["opening_over_50"]["end_exclusive"], 8)
        self.assertEqual(episodes["tail_150"]["samples"]["pacing"]["n"], 150)
        for row in rows[-14:-4]:
            row[-1] = "66"
        self.assertIsNone(op.analyze(h, rows, records)["cloud_episodes"]["tail_150"])

    def test_drift_is_one_diagnostic(self):
        for k in ("creek_flow", "creek_lens", "cloud_mips", "glint_control", "view_audit"):
            with self.assertRaises(ValueError):
                op.check(Path("unused"), Path("unused"), drift_probe=True, **{k: True})

    def test_worker_and_end_physics_are_distinct_and_keep_offsets(self):
        h, rows, records = capture()
        self.assertIsNone(op.analyze(h, rows, records)["physics_waits"])
        h.extend(op.PHYSICS)
        for row in rows:
            row.extend(["0", "0"])
        for i in (0, 5, 15, 20, len(rows)-6):
            rows[i][-2:] = ["6", "7"]
        rows[16][1], rows[-5][1] = "80", "90"
        rows[20][-1] = ""
        rows[21][-2:] = ["5", "10"]
        result = op.analyze(h, rows, records)["physics_waits"]
        self.assertEqual(result["first_raw"], [5, 15, len(rows)-6])
        self.assertEqual(result["reported"], len(rows)-11)
        self.assertEqual(result["same_row_over_33_3"], 1)
        self.assertEqual(result["next_row_over_33_3"], 2)
        self.assertEqual(result["context"][0]["raw"], 4)

    def test_cloud_visibility_edges_do_not_assume_synchronous_recovery(self):
        h, rows, events = capture()
        h.extend(["GPUTime", "GPU/VolumetricCloud", "Exclusive/RenderThread/EventWait/Visibility",
                  "DrawSceneCommand_StartDelay"])
        for i, row in enumerate(rows):
            row.extend(["80" if i < 7 else "15", "20", "60" if i < 6 else "1", "72"])
            row[2] = "22" if i < 7 else "1"
        rows[7][2] = ""
        rows[1][-4], rows[2][-4] = "0", ""
        rows[-1][1] = "50"
        report = op.analyze(h, rows, events)["stall_signals"]
        self.assertEqual(report["leading"]["missing_or_zero_gpu"], 2)
        self.assertEqual(report["leading"]["coincident"], 3)
        self.assertEqual(report["retained"]["first_coincident"], [5])
        self.assertEqual(report["retained"]["gpu_at_most_20"], 1)
        self.assertEqual(report["trailing"]["slow"], 1)
        span = report["longest_raw_shadow_span"]
        self.assertEqual((span["begin_raw"], span["end_exclusive"], span["span_ms"]), (0, 7, 700.))
        self.assertEqual(span["signals"][h[-2]]["last_high_in_shadow_span"], 5)
        self.assertIsNone(span["signals"][h[2]]["next_raw_value"])
        self.assertEqual(span["edges"][2]["samples"]["GPUTime"], 15.)
        self.assertEqual(span["edges"][3]["samples"]["FrameTime"], 20.)

    def test_unreported_gpu_is_never_a_fast_gpu(self):
        report = op.analyze(*capture())["stall_signals"]
        self.assertEqual(report["retained"]["gpu_at_most_20"], 0)
        self.assertEqual(report["retained"]["missing_or_zero_gpu"], 3)
        self.assertIsNone(report["longest_raw_shadow_span"])

    def test_predecessors_preserve_edges_and_isolate_onset(self):
        h, rows, events = capture()
        h.append("Exclusive/GameThread/EventWait")
        for i, row in enumerate(rows):
            row.append(str(i))
        # 5 itself has no retained predecessor. 6 and 7 are consecutive.
        rows[21][1] = "40"
        rows[34][1] = "50"
        rows[-5][1] = "70"
        result = op.analyze(h, rows, events)
        pre = result["before_slow"]
        self.assertEqual((pre["n"], pre["also_slow"]), (4, 2))
        onset = result["quiet_before_slow"]
        self.assertEqual(onset["n"], 1)
        self.assertEqual(onset["counters"][h[-1]]["reported"]["median"], 20)
        self.assertEqual(result["quiet_before_ordinary"]["also_slow"], 0)
        self.assertEqual(pre["n"]+result["before_ordinary"]["n"], len(rows)-11)

    def test_both_excluded_edges_survive_first_recovery(self):
        h, rows, events = capture()
        rows[1][1] = "20"
        rows[2][0] = "Private event"
        rows[4][2] = "69.04"
        rows[-2][2] = "0"
        rows[-1][2] = ""
        rows[-1][1] = "140"
        h.append("Unrelated")
        rows[0].append("private")
        result = op.analyze(h, rows, events)
        edges = result["edge_rows"]
        self.assertEqual(result["raw_opening"]["end_exclusive"], 1)
        self.assertEqual([r["row"] for r in edges["leading"]], list(range(5)))
        self.assertEqual([r["row"] for r in edges["trailing"]], list(range(563, 568)))
        self.assertEqual(edges["leading"][-1]["samples"][h[2]], 69.04)
        self.assertEqual(edges["trailing"][-2]["samples"][h[2]], 0)
        self.assertIsNone(edges["trailing"][-1]["samples"][h[2]])
        self.assertEqual(result["whole"]["pacing"]["over_33_3_ms"], 3)
        self.assertEqual(result["worst_retained_raw"], 5)
        self.assertIsNone(result["cloud_episodes"]["longest_later_shadow_over_2"])
        for label in ("private", "events", "cmd:", "unrelated", "gputime"):
            self.assertNotIn(label, json.dumps(edges, allow_nan=False).lower())

    def test_invalid_trailing_timing_fails_even_outside_report(self):
        h, rows, events = capture()
        rows[-1][1] = "nan"
        with self.assertRaises(ValueError):
            op.analyze(h, rows, events)

    def test_depths_can_outlast_high_gpu_opening(self):
        h, rows, events = capture()
        h.append("GPU/ShadowDepths")
        for i, row in enumerate(rows):
            row.append("9" if i < 214 else "7")
        result = op.analyze(h, rows, events)["cloud_episodes"]
        self.assertEqual(result["opening_over_50"]["end_exclusive"], 8)
        self.assertIsNone(result["longest_later_shadow_over_2"])
        self.assertEqual(result["longest_shadow_depths_over_7"]["begin_raw"], 5)
        self.assertEqual(result["longest_shadow_depths_over_7"]["end_exclusive"], 214)

    def test_cloud_episodes_with_offset_and_gap(self):
        h, rows, events = capture()
        h.append("GPU/CaptureConvolveSkyEnvMap")
        for i, row in enumerate(rows):
            row.append("6" if i in (4, 5, 7, 400, 565) else "5")
        rows[8][1] = "50"
        for i in range(8, 55):
            rows[i][2] = "11" if i % 2 == 0 else "10"
        rows[13][2] = ""
        rows[20][2] = "0"
        rows[43][2] = "2"
        result = op.analyze(h, rows, events)["cloud_episodes"]
        self.assertEqual(result["opening_over_50"]["end_exclusive"], 8)
        self.assertEqual(result["sky_over_5"]["first_rows"], [5, 7, 400])
        tail = result["longest_later_shadow_over_2"]
        self.assertEqual((tail["begin_raw"], tail["end_exclusive"]), (21, 43))
        self.assertEqual(tail["over_10_shadow"]["count"], 11)
        self.assertEqual(tail["span_ms"], 440)
        self.assertEqual(result["remaining_after_run"]["begin_raw"], 43)

    def test_no_cloud_measurement_or_entirely_slow(self):
        h, rows, events = capture()
        h[2] = "Unknown"
        for row in rows:
            row[1] = "51"
        result = op.analyze(h, rows, events)["cloud_episodes"]
        self.assertIsNone(result["sky_over_5"])
        self.assertIsNone(result["longest_later_shadow_over_2"])
        self.assertIsNone(result["opening_over_50"]["over_10_shadow"])
        self.assertEqual(result["opening_over_50"]["end_exclusive"], 563)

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
        scene = dict(quality_groups=[2]*5, creek=dict(nodes=152, midpoints=133), bank=None,
                     recipe=3, post_capture_lens=None)
        with patch.object(op.Pair, "evidence", return_value=("ID", scene)), \
             patch.object(op.Capture, "read_csv", return_value=(h, rows, op.FLAGS)) as reader, \
             patch.object(Path, "read_text", return_value=log) as source:
            report = op.check(Path("fixture"), Path("profile"))
            reader.assert_called_once_with(Path("profile"), expected_id="ID", check_command=ANY,
                                           creek_lens=False, shadow_pulse=False, fir_arm=None, view_audit=False,
                                           meadow_pulse=False, steady=None, classic=False, settled=False)
            verify = reader.call_args.kwargs["check_command"]
            verify(" ".join(op.REQUIRED))
            for trial in ("-SoilArm=Loam", "-SlateStudy", "-DepositTrial", "-CloudBudget=1", "-ViewAudit",
                          "-CloudPrelude=0", "-CloudMips", "-deterministic", "-fps=30", "-BudgetProbe",
                          "-CreekFlowPair", "-CreekLensPair", "-ReachVerify", "-ReachTerms",
                          "-ReachAudit", "-ReachImmediate", "-CloudShadowPulse", "-MeadowPulse"):
                with self.assertRaises(ValueError):
                    verify(" ".join(op.REQUIRED | {trial}))
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"), creek_flow=True)
            for extra in ({"prelude": 0}, {"budget_probe": True}, {"creek_flow": True}):
                with self.assertRaises(ValueError):
                    op.check(Path("fixture"), Path("profile"), reach="stock", **extra)
            scene["bank"] = dict(wet=1611, reverse=44)
            source.return_value = log.replace("Line: ", "Line: -CreekFlowPair ")
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"))
            flow = op.check(Path("fixture"), Path("profile"), creek_flow=True)
            self.assertEqual(flow["bank"], scene["bank"])
            with self.assertRaises(ValueError):
                reader.call_args.kwargs["check_command"](" ".join(op.REQUIRED))
            scene["bank"] = None
            scene.update(recipe=4, firs=7342)
            source.return_value = log
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"), view_audit=True)
            source.return_value = log.replace("Line: ", "Line: -ViewAudit ")
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"), view_audit=True)
            role = ("GENESIS_VIEW_AUDIT role=host n=558 view=1000x620 output=1000x600@0,10 "
                    "raster=669x401@0,0 secondary=1.000000000 primary=1 filter=0 aa=4 screen=1 "
                    "cuts=0 changes=1 unknown=1 fov=74.00000,75.00000\n")
            source.return_value = source.return_value.replace("GENESIS_FACE",
                "Capture started. CSV ID: private\nGENESIS_VIEW_AUDIT begin roles=2 trim=5\nGENESIS_FACE")
            source.return_value += ("\nCapture Stop requested\n"+role+role.replace("host", "peer")+
                                    "GENESIS_VIEW_AUDIT complete raw=568 trimmed=558\nLog file closed,\n")
            reader.return_value = (h+["ULViewOrdinal"], [r+[str(i+1)] for i, r in enumerate(rows)], op.FLAGS)
            result = op.check(Path("fixture"), Path("profile"), view_audit=True)
            self.assertTrue(result["view_audit_requested"])
            self.assertEqual(result["camera_views"]["host"]["raster"], [0, 0, 669, 401])
            self.assertIsNone(report["camera_views"])
            reader.return_value = (h, rows, op.FLAGS)
            validate = reader.call_args.kwargs["check_command"]
            validate(" ".join(op.REQUIRED | {"-ViewAudit"}))
            with self.assertRaises(ValueError):
                validate(" ".join(op.REQUIRED))
            source.return_value = log
            self.assertEqual(report["raw"], 568)
            reader.return_value = (h, rows, op.FLAGS | {"NoCloudShadow"})
            with self.assertRaises(ValueError):
                op.check(Path("fixture"), Path("profile"))
            reader.return_value = (h, rows, op.FLAGS)
            for arg in ("-CloudBudget", "-NoCloudShadow", "-ChannelVerify", "-ClearTrial",
                        "-SoilArm=Loam", "-DepositBed", "-SlateStudy", "-LoamTrial"):
                source.return_value = log.replace("Line: ", "Line: " + arg + " ")
                with self.assertRaises(ValueError):
                    op.check(Path("fixture"), Path("profile"))


if __name__ == "__main__":
    unittest.main()

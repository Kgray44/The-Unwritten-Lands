"""python -B -m unittest Tools.Performance.Qualification.TestQualification"""
import json
from pathlib import Path
import tempfile
import unittest

from .Capture import audit, builds
from .Compare import compare, template, validate
from .Pair import check
from .Routes import CAMERAS, FACES, cases


class Qualification(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)

    def profile(self, i, times, flags=""):
        filename = self.root / f"{i}.csv"
        header = "EVENTS,FrameTime,GPUTime,PSO/PSOMisses,RenderThreadTime,GPUMem/LocalUsedMB,GPUMem/LocalBudgetMB\n"
        body = "".join(f"Cmd: Input.+key TestPrivate,{t},0,0,2,5,10\n" for t in times)
        trailer = f"[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],0,[commandline],private{i} {flags}\n"
        filename.write_text(header + body + header.rstrip() + ",GPU/SlateUI\n" + trailer)
        return filename

    def test_matrix(self):
        data = list(cases())
        self.assertEqual(len(data), 16 + 45)
        self.assertEqual({v["id"] for v in data[:16]}, {f"B{i:02}" for i in range(1, 17)})
        self.assertEqual(len(set((v["face"], v["camera"]) for v in data[16:])), len(FACES)*len(CAMERAS))
        self.assertEqual(data[15]["kind"], "photography")

    def test_tail_segments_and_privacy(self):
        r = audit(self.profile(0, range(1, 102)), 0, 100, [.003, .006])
        p = r["pacing"]
        self.assertAlmostEqual(p["low_1pct_hz"], 1000/100.5)
        self.assertAlmostEqual(p["engine_hz"], 1000/51)
        self.assertEqual((p["p95"], p["p99"], p["over_budget"]), (96, 100, 91))
        self.assertEqual([v["pacing"]["n"] for v in r["segments"]], [2, 1, 98])
        self.assertEqual(r["worst"]["event_classes"], ["input"])
        self.assertNotIn("TestPrivate", json.dumps(r))
        self.assertNotIn("private0", json.dumps(r))

    def test_hidden_meadow_is_not_ordinary_timing(self):
        for flag in ("-MeadowPulse", "-Other=-meadowpulse", "-MeadowPulse=0"):
            with self.assertRaises(ValueError):
                audit(self.profile(0, [19]*24, flag), 0)

    def test_group_threshold_and_gap_do_not_hide_stalls(self):
        # Exact 250 ms quiet gap joins. A 251 ms gap starts a fresh group.
        times = [17, 40, *([25]*10), 50, *([25]*10), 1, 80, 33.3, 17]
        result = audit(self.profile(0, times), 1)
        h = result["hitch_groups"]
        self.assertEqual((h["slow_count"], h["group_count"]), (3, 2))
        self.assertEqual(h["slow_count"], result["pacing"]["over_33_3_ms"])
        self.assertAlmostEqual(h["excess_ms"], 70.1)
        a, b = h["groups"]
        self.assertEqual((a["peak_raw"], a["hits"], a["over_50"]), (24, 1, 1))
        self.assertEqual((b["first_raw"], b["last_raw"], b["hits"]), (1, 12, 2))
        self.assertEqual((b["start_ms"], b["end_ms"]), (0, 340))
        self.assertIsNone(h["slow_rows"]["CPUUsage_Idle"])
        self.assertIsNone(h["slow_rows"]["GPUTime"])
        self.assertEqual(h["slow_rows"]["PSO/PSOMisses"]["n"], 3)

    def test_hitch_group_limit_and_real_gauge_zero(self):
        times = ([40]+[30]*9)*10 + [90]
        f = self.profile(0, times)
        f.write_text(f.read_text().replace("PSO/PSOMisses", "CPUUsage_Idle"))
        h = audit(f, 0)["hitch_groups"]
        self.assertEqual((h["group_count"], h["omitted_groups"], h["slow_count"]), (11, 3, 11))
        self.assertEqual(h["groups"][0]["peak_raw"], 100)
        self.assertEqual(h["slow_rows"]["CPUUsage_Idle"]["median"], 0.)
        self.assertEqual(h["other_rows"]["CPUUsage_Idle"]["n"], 90)
        self.assertIsNone(audit(f, 0, long_run=True)["hitch_groups"])
        clear = audit(self.profile(1, [20]*12), 0)["hitch_groups"]
        self.assertEqual(clear["groups"], [])
        self.assertEqual(clear["excess_ms"], 0)

    def test_strict_thresholds_and_zero_coverage(self):
        r = audit(self.profile(0, [80, 33.3, 33.3001, 50., 50.0001, 99], "-PairAudit"), 1)
        self.assertEqual([r["pacing"][k] for k in ("over_33_3_ms", "over_50_ms")], [3, 1])
        self.assertEqual(r["worst"]["raw_index"], 4)
        self.assertEqual(r["local_usage_pct_of_budget"]["maximum"], 50)
        c = r["counters"]
        self.assertEqual(c["PSO/PSOMisses"]["stats"]["n"], 4)
        self.assertEqual(c["PSO/PSOMisses"]["total"], 0)
        self.assertTrue(c["RenderThreadTime"]["excluded"])
        self.assertIsNone(c["RenderThreadTime"]["stats"])
        self.assertEqual(c["GPUTime"]["zeros"], 4)
        self.assertIsNone(c["GPUTime"]["stats"])
        self.assertFalse(c["GPU/Fog"]["present"])
        self.assertEqual(c["GPU/SlateUI"]["blank"], 4)

    def test_malformed_capture(self):
        for x in ("nan", "inf", -1, 0, ""):
            with self.assertRaises(ValueError):
                audit(self.profile(0, [x]), 0)
        for old, new in [("reached],0", "reached],1"), ("Input.+key", "HighResShot"),
                         ("EVENTS,FrameTime", "EVENTS,NoFrame"),
                         ("GPU/SlateUI", "FrameTime"), ("[HasHeaderRowAtEnd]", "[Truncated]")]:
            p = self.profile(0, [1])
            p.write_text(p.read_text().replace(old, new))
            with self.assertRaises(ValueError):
                audit(p, 0)
        for arg in ("-CoastShots", "-FaceShots=1", "-ShadowShots", "-ExplorerShots", "-CameraShots"):
            with self.assertRaises(ValueError):
                audit(self.profile(0, [1], arg), 0)

    def test_drilldown(self):
        data = audit(self.profile(0, [51]*10 + [10, 99, 10, 10, 10], "-PairAudit=1"), 0)
        rows = data["drilldown"]
        self.assertEqual([r["raw_index"] for r in rows], list(range(7)) + [9, 10, 11, 12, 13])
        self.assertEqual(rows[-3]["start_ms_in_window"], 520.)
        self.assertEqual(rows[-3]["values"]["PSO/PSOMisses"], 0.)
        self.assertNotIn("RenderThreadTime", rows[-3]["values"])
        self.assertNotIn("TestPrivate", json.dumps(rows))

    def test_repeated_unrelated_draw_groups(self):
        p = self.profile(1, [10, 20])
        p.write_text(p.read_text().replace(",GPU/SlateUI", ",DrawCall/Lights,DrawCall/Lights"))
        result = audit(p, 0)
        self.assertEqual(result["pacing"]["median"], 15)
        self.assertEqual(result["ignored_duplicate_columns"], 1)
        self.assertEqual(audit(p, 0, long_run=True)["pacing"], result["pacing"])
        p.write_text(p.read_text().replace("DrawCall/Lights", "GPU/Lights"))
        with self.assertRaises(ValueError):
            audit(p, 0)

    def paired(self, i):
        uid = f"{i + 10:032x}"
        csv = self.profile(i, [12]*14, "-PairAudit")
        csv.write_text(csv.read_text().replace("[commandline]", f"[csvid],{uid},[commandline]"))
        log = self.root / f"{i}.log"
        log.write_text("LogInit: Command Line: -PairAudit -CreekPair -ExpectBalanced\n"
                       "GENESIS_PAIR_BALANCED settings=[2, 2, 2, 2, 2]\n"
                       "GENESIS_ISLAND digest=65c76b9b vertices=66049\n"
                       "GENESIS_ISLAND digest=65c76b9b vertices=66049\n"
                       "GENESIS_ISLAND digest=65c76b9b vertices=66049\n"
                       "GENESIS_CREEK_PAIR PASS nodes=152 midpoints=133\n"
                       "GENESIS_PAIR joined host=2 peer=2 local=True remote=True "
                       "grove=[('SM_BoulderFit', 1525), ('SM_BoulderFit', 3128), ('SM_FirNanite', 7342)]\n"
                       f"LogCsvProfiler: Display: Capture started. CSV ID: {uid.upper()}\n"
                       "GENESIS_PAIR PASS local listen server and remote client\n"
                       "GENESIS_PAIR_RESTORE original=[3, 3, 3, 3, 3] restored=[3, 3, 3, 3, 3]\n"
                       "LogCsvProfiler: Display: Capture Ended. Writing CSV to file : private\n"
                       "Log file closed,\n")
        return log, csv

    def test_pair_log_binding(self):
        log, csv = self.paired(0)
        seen = set()
        result = check(log, csv, seen_ids=seen)
        self.assertEqual(result["paired_pie"]["boulder_batches"], [1525, 3128])
        self.assertEqual(result["paired_pie"]["creek"]["midpoints"], 133)
        self.assertNotIn("0"*31, json.dumps(result))
        self.assertNotIn("private", json.dumps(result))
        with self.assertRaisesRegex(ValueError, "Repeated paired"):
            check(log, csv, seen_ids=seen)
        with self.assertRaisesRegex(ValueError, "do not match"):
            check(log, self.paired(1)[1])
        clean = log.read_text()
        for old, new in (("PASS local", "MISSING local"), ("-CreekPair", "-FaceShots"),
                         ("-ExpectBalanced", "GENESIS_REVIEW YIELD"), ("7342", "bad"),
                         ("restored=[3", "restored=[2"), ("Capture Ended", "NO END"),
                         ("Log file closed,", "GENESIS_PAIR PASS local listen server and remote client\nLog file closed,")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                log.write_text(clean.replace(old, new))
                check(log, csv)

    def test_material_control_cannot_be_treated_as_stock(self):
        from . import Pair
        log, csv = self.paired(0)
        clean, baseline = log.read_text(), csv.read_text()
        mark = "GENESIS_PAIR_CONTROL creek=M_CreekGlints\n"
        tagged = clean.replace("-PairAudit", "-PairAudit -GlintControl")
        run = tagged.replace("GENESIS_PAIR joined", mark+"GENESIS_PAIR joined")
        log.write_text(run)
        Pair.evidence(log, glint_control=True)
        with self.assertRaises(ValueError):
            check(log, csv)
        for bad in (clean, tagged, run.replace(mark, mark+mark), run.replace("Glints", "Storm"),
                    run.replace("-GlintControl", ""), run.replace("-GlintControl", "-glintcontrol"),
                    tagged+mark, run.replace("-GlintControl", "-GlintControlExtra")):
            log.write_text(bad)
            with self.assertRaises(ValueError):
                Pair.evidence(log, glint_control=True)
        log.write_text(clean)
        csv.write_text(baseline.replace("-PairAudit", "-PairAudit -GlintControl"))
        with self.assertRaises(ValueError):
            check(log, csv)
        with self.assertRaises(ValueError):
            audit(csv)

    def test_pair_excludes_staging_controls_and_receipts(self):
        log, csv = self.paired(0)
        for source in (log, csv):
            clean = source.read_text()
            for flag in ("-GroundImmediate", "-gRoUndAudit", '"-GroundVerify"', "-ArrivalControl",
                         "-ArrivalNormals", "-ArrivalPoints", "-ArrivalBoth", "-ArrivalBoth=0",
                         "-RillIndexStock", "-RillIndexReserve", "-RillIndexVerify", "-RILLINDEXPages",
                         "-CreekLensPair", "-Hidden=-CreekLensPairX", "-SpraysArm=bark", "-bad=-SPRAYSarm=control"):
                source.write_text(clean.replace("-PairAudit", "-PairAudit "+flag))
                with self.subTest(source=source.suffix, flag=flag), self.assertRaises(ValueError):
                    check(log, csv)
            source.write_text(clean)
        clean = log.read_text()
        for stamp in ("GENESIS_GROUND_COST", "GENESIS_GROUND_CHECK", "GENESIS_ARRIVAL",
                      "GENESIS_RILL_INDEX", "GENESIS_LENS", "GENESIS_SPRAYS"):
            log.write_text(stamp+" stage=1\n"+clean)
            with self.subTest(stamp=stamp), self.assertRaises(ValueError):
                check(log, csv)
        log.write_text("GENESIS_BED_LAYOUT planned=1\n"+clean)
        check(log, csv)

    def test_fir_experiment_requires_matched_worlds(self):
        from . import Capture, FirTrial, Pair
        log, csv = self.paired(0)
        start = "GENESIS_SPRAYS join arm=bark worlds=2 firs_each=7342 authored_m=145\n"
        end = start.replace(" join ", " finish ")
        stop = 'CSVEvent "Cmd: CsvProfile STOP" [Frame 13]\n'
        flag = "-PairAudit -SpraysArm=bark"
        run = log.read_text().replace("65c76b9b", "6670f321").replace("-PairAudit", flag)
        run = run.replace("GENESIS_PAIR joined", start+"GENESIS_PAIR joined")
        run = run.replace("GENESIS_PAIR PASS", stop+end+"GENESIS_PAIR PASS")
        log.write_text(run)
        uid, scene = Pair.evidence(log, fir_arm="bark")
        self.assertEqual(scene["fir_trial"]["arm"], "bark")
        from .TestDrainage import section
        layout = [s for s in section("outlet") if "GENESIS_DRAINAGE" not in s and "GENESIS_REACH" not in s]
        layout.insert(-1, "GENESIS_SEA vertices=83339 triangles=165652 depth_m=5.00 build_ms=12.34")
        layout += ["GENESIS_SHINGLE count=1784", "GENESIS_GROVE SM_FirNanite count=7357 placement_ms=1.00",
                   "GENESIS_STONES count=3128 vertices=74 tiles=1887 radius_cm=490.1"]
        build = "\n".join("[2026.12.17-00.00.00:000][  1]LogTemp: Display: "+s for s in layout)
        current = (run.replace("GENESIS_ISLAND digest=6670f321 vertices=66049", build)
                   .replace("7342", "7357").replace("1525", "1784")
                   .replace("nodes=152 midpoints=133", "nodes=151 midpoints=132"))
        log.write_text(current)
        self.assertEqual(Pair.evidence(log, fir_arm="bark")[1]["fir_trial"]["firs_each"], 7357)
        for old, bad in (("83339", "81192"), ("7357", "7342"), ("firs_each=7357", "firs_each=7342"),
                         ("80321", "71009"), ("nodes=151", "nodes=152")):
            log.write_text(current.replace(old, bad, 1))
            with self.assertRaises(ValueError):
                Pair.evidence(log, fir_arm="bark")
        log.write_text(run)
        with self.assertRaises(ValueError):
            Pair.evidence(log)
        for a, b in ((start, ""), (end, ""), (stop+end, end+stop), (start, start+start),
                     ("7342", "7341"), ("145", "0"), ("6670f321", "65c76b9b"),
                     ("-SpraysArm=bark", "-SpraysArm=control"), ("arm=bark", "arm=both")):
            log.write_text(run.replace(a, b))
            with self.assertRaises(ValueError):
                Pair.evidence(log, fir_arm="bark")
        profile = csv.read_text().replace("-PairAudit", flag)
        verify = lambda text: FirTrial.control(text, "bark")
        for bad in ("-PairAudit", flag+" "+flag, flag+" -NativeFirLOD", flag.replace("bark", "both")):
            csv.write_text(profile.replace(flag, bad))
            with self.assertRaises(ValueError):
                Capture.read_csv(csv, expected_id=uid, check_command=verify, fir_arm="bark")
        csv.write_text(profile)
        Capture.read_csv(csv, expected_id=uid, check_command=verify, fir_arm="bark")
        with self.assertRaises(ValueError):
            Capture.read_csv(csv, fir_arm="bark")
        with self.assertRaises(ValueError):
            audit(csv)

    def test_bank_checks_must_match_log_and_csv(self):
        log, csv = self.paired(0)
        ordinary = log.read_text()
        tagged = csv.read_text().replace("-PairAudit", "-PairAudit -CreekFlowPair")
        receipt = "GENESIS_BANK_PAIR PASS wet=1611 reverse=44\n"
        run = ordinary.replace("-CreekPair", "-CreekPair -CreekFlowPair").replace(
            "GENESIS_PAIR joined", receipt+"GENESIS_PAIR joined")
        log.write_text(run)
        with self.assertRaises(ValueError):
            check(log, csv)
        csv.write_text(tagged)
        self.assertEqual(check(log, csv)["paired_pie"]["bank"], dict(wet=1611, reverse=44))
        for invalid in (ordinary, run.replace(receipt, ""), run.replace(receipt, receipt*2),
                        run.replace(receipt, "")+receipt, receipt+run.replace(receipt, ""),
                        run.replace("wet=1611", "wet=4789"), run.replace("wet=1611", "wet=100"),
                        run.replace("reverse=44", "reverse=0"), run.replace("reverse=44", "reverse=1612"),
                        run.replace("-CreekFlowPair", ""), run.replace("-CreekFlowPair", "-creekflowpair")):
            log.write_text(invalid)
            with self.assertRaises(ValueError):
                check(log, csv)
        log.write_text(run)
        for suffix in ("=0", " -CreekFlowPair", "Extra"):
            csv.write_text(tagged.replace("-CreekFlowPair", "-CreekFlowPair"+suffix))
            with self.assertRaises(ValueError):
                check(log, csv)

    def test_pair_binds_reference_worlds_and_v4_bank(self):
        log, csv = self.paired(0)
        original = log.read_text()
        self.assertEqual(check(log, csv)["paired_pie"]["recipe"], 3)
        marked = original.replace("65c76b9b", "6670f321")
        island = "GENESIS_ISLAND digest=6670f321 vertices=66049\n"
        for bad in (marked.replace("6670f321", "65c76b9b", 1), marked.replace("6670f321", "abcabcab"),
                    marked.replace(island, "", 1), marked.replace(island, ""), island+marked,
                    marked.replace(island, "", 1)+island, marked.replace("66049", "66048", 1)):
            log.write_text(bad)
            with self.assertRaises(ValueError):
                check(log, csv)
        csv.write_text(csv.read_text().replace("-PairAudit", "-PairAudit -CreekFlowPair"))
        run = marked.replace("-CreekPair", "-CreekPair -CreekFlowPair").replace(
            "GENESIS_PAIR joined", "GENESIS_BANK_PAIR PASS wet=1611 reverse=44 dry=3177\nGENESIS_PAIR joined")
        log.write_text(run)
        result = check(log, csv)["paired_pie"]
        self.assertEqual(result["recipe"], 4)
        self.assertNotIn("6670f321", json.dumps(result))
        self.assertEqual(result["bank"], dict(wet=1611, reverse=44, dry=3177))
        for suffix in ("", " dry=100", " dry=3178", " dry=3177 dry=3177"):
            log.write_text(run.replace(" dry=3177", suffix))
            with self.assertRaises(ValueError):
                check(log, csv)

    def test_separate_creek_lens_route_and_private_eye(self):
        from . import Capture, LensEvidence, Pair
        log, csv = self.paired(0)
        marks = ("GENESIS_LENS view=host time=14.292 eye=<private> field=0.3986 material=0.3853 "
                 "expected_specular=0.17602\n"
                 "GENESIS_LENS view=peer time=14.323 eye=<private> field=1.0000 material=1.0000 "
                 "expected_specular=0.12180\n"
                 "GENESIS_LENS PASS distinct local creek material inputs\n")
        bare = log.read_text().replace("65c76b9b", "6670f321").replace("-PairAudit", "-PairAudit -CreekLensPair")
        stop = "LogCsvProfiler: Display: Capture Ended. Writing CSV to file : private\n"
        bare = bare.replace(stop, "").replace("GENESIS_PAIR PASS", stop+"GENESIS_PAIR PASS")
        run = bare.replace("GENESIS_PAIR PASS", marks+"GENESIS_PAIR PASS")
        log.write_text(run)
        uid, scene = Pair.evidence(log, creek_lens=True)
        self.assertEqual(scene["post_capture_lens"]["host"]["material"], .3853)
        selected = run.replace("-CreekLensPair", "-CreekLensPair -FacetSaved")
        log.write_text(selected)
        Pair.evidence(log, creek_lens=True, facet_saved=True)
        with self.assertRaises(ValueError):
            Pair.evidence(log, creek_lens=True)
        for flag in ("-FacetSavedX", "-FacetTrial", "-Hidden=-FacetSaved", "-facetsaved",
                     "-FacetSaved -FacetSaved", ""):
            with self.assertRaises(ValueError):
                LensEvidence.control("-CreekLensPair "+flag, True, facet_saved=True)
        log.write_text(run)
        self.assertNotIn("private", json.dumps(scene))
        plain = csv.read_text()
        verify = lambda s: LensEvidence.control(s, True)
        with self.assertRaises(ValueError):
            Capture.read_csv(csv, expected_id=uid, check_command=verify, creek_lens=True)
        csv.write_text(plain.replace("-PairAudit", "-PairAudit -CreekLensPair"))
        Capture.read_csv(csv, expected_id=uid, check_command=verify, creek_lens=True)
        with self.assertRaises(ValueError):
            Capture.read_csv(csv)
        with self.assertRaises(ValueError):
            check(log, csv)
        for bad in (bare, marks+bare, bare+marks, run+marks, run.replace("host", "peer", 1),
                    run.replace("view=peer", "view=host"), run.replace("6670f321", "65c76b9b"),
                    run.replace("0.17602", "0.21000"), run.replace("field=1.0000", "field=1.0001"),
                    run.replace("1.0000 expected_specular=0.12180", "0.3853 expected_specular=0.17602"),
                    run.replace("-CreekLensPair", ""), run.replace("-CreekLensPair", "-CreekLensPairX"),
                    run.replace("-CreekLensPair", "-CreekLensPair -RillIndexPages")):
            log.write_text(bad)
            with self.assertRaises(ValueError):
                Pair.evidence(log, creek_lens=True)

    def test_observed_views_with_bound_csv_and_trim(self):
        from Tools.Performance.Atmosphere import Opening, TestOpening
        log, csv = self.paired(0)
        uid = f"{10:032x}"
        header, rows, records = TestOpening.capture()
        command = " ".join(sorted(Opening.REQUIRED-{"-creekpair", "-expectbalanced", "-pairaudit"}))
        command += " -PairAudit -CreekPair -ExpectBalanced -ViewAudit"
        text = log.read_text().replace("65c76b9b", "6670f321").replace("-PairAudit -CreekPair -ExpectBalanced", command)
        role = ("GENESIS_VIEW_AUDIT role=host n=558 view=1000x620 output=1000x600@0,10 "
                "raster=669x401@0,0 secondary=1.000000000 primary=1 filter=0 aa=4 screen=1 "
                "cuts=0 changes=1 unknown=1 fov=74.00000,75.00000\n")
        marks = ("GENESIS_VIEW_AUDIT begin roles=2 trim=5\nGENESIS_FACE selected=3\nGENESIS_RUNOFF_PAIR PASS\n"
                 + "".join(f'CSVEvent "Cmd: {key}" [Frame {i}]\n' for i, key in records)
                 + "Capture Stop requested\n"+role+role.replace("host", "peer")+
                 "GENESIS_VIEW_AUDIT complete raw=568 trimmed=558\nLogCsvProfiler: Display: Frames : 568\n")
        text = text.replace("GENESIS_PAIR PASS", marks+"GENESIS_PAIR PASS")
        log.write_text(text)
        fields = ",".join(header+["ULViewOrdinal"])+"\n"
        data = fields+"".join(",".join(r+[str(i)])+"\n" for i, r in enumerate(rows, 1))+fields
        data += f"[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],0,[csvid],{uid},[commandline],{command}\n"
        csv.write_text(data)
        result = Opening.check(log, csv, view_audit=True)
        self.assertEqual(result["camera_views"]["samples_each"], result["whole"]["pacing"]["n"])
        self.assertNotIn(uid, json.dumps(result))
        with self.assertRaises(ValueError):
            Opening.check(log, csv)
        with self.assertRaises(ValueError):
            check(log, csv)
        for src, dst in (("ULViewOrdinal", "Other"), (uid, "b"*32), ("-ViewAudit", "-ViewAudit=0"),
                         (",567\n", ",566\n")):
            csv.write_text(data.replace(src, dst))
            with self.assertRaises(ValueError):
                Opening.check(log, csv, view_audit=True)

    def test_pair_comparison(self):
        paths = self.fixtures()
        for i, path in enumerate(paths):
            log, csv = self.paired(i)
            run = json.loads(path.read_text())
            run.update(mode="paired_pie", pair_log=log.name, csv=csv.name)
            path.write_text(json.dumps(run))
        self.assertEqual(compare(paths)["mode"], "paired_pie")
        log.write_text(log.read_text().replace("7342", "7381"))
        with self.assertRaisesRegex(ValueError, "observed paired scenes"):
            compare(paths)
        del run["pair_log"]
        path.write_text(json.dumps(run))
        with self.assertRaisesRegex(ValueError, "pair_log"):
            compare(paths)

    def test_generation(self):
        log = self.root / "build.log"
        log.write_text("[2026.12.17-00.00.00:000] GENESIS_GROVE SM_FirNanite count=7342 placement_ms=1 register_ms=2\n"
                       "[2026.12.17-00.00.00:003] GENESIS_ISLAND digest=private vertices=66049 "
                       "sample_ms=10 collision_ms=20 total_ms=120\n")
        self.assertEqual(builds(log)[0]["generated"][0]["count"], 7342)
        self.assertNotIn("private", str(builds(log)))

    def test_soak_reader(self):
        path = self.profile(1, [16.67] * 20010)
        with self.assertRaises(ValueError):
            audit(path)
        result = audit(path, long_run=True)
        self.assertEqual(result["pacing"]["n"], 20000)
        self.assertEqual(list(result["counters"]), ["FrameTime"])
        self.assertIsNone(result["local_usage_pct_of_budget"])
        with self.assertRaises(ValueError):
            audit(self.profile(1, [10], "-ShadowShots"), 0, long_run=True)

    def fixtures(self, **last):
        paths = []
        for i in range(6):
            obj = {k: "fixture" if v is None else v for k, v in template().items()}
            obj.update(sha="ab"[i % 2]*40, route="B03", mode="editor_game", output=[2560, 1600],
                       seed=1166, recipe=3, radius_m=512, relief_m=84, vsync=False, cap_hz=0,
                       viewport=[2560, 1600], internal=[2560, 1600], target_hz=60,
                       quality={"shadows": 2}, adaptation=False, screenshot=False, contaminated=False,
                       frame_generation=False, dynamic_resolution=False, warmup_s=60, trace_overhead_ms=.1,
                       asset_digest="3"*64, scene_digest="4"*64, path_digest="5"*64,
                       captured_utc=f"2026-12-17T00:0{i}:00Z", admission="PASS", outcome="PASS",
                       fidelity="PASS", csv=self.profile(i, [10 - i % 2]*12).name)
            if i == 5:
                obj.update(last)
            p = self.root / f"{i}.json"
            p.write_text(json.dumps(obj))
            paths.append(p)
        return paths

    def test_repeated_matched(self):
        report = compare(self.fixtures())
        self.assertEqual(report["observed"]["p95"]["percent_saved"], 10)
        self.assertFalse(report["observed"]["median"]["ranges_overlap"])
        self.assertNotIn("fixture", str(report))

    def test_unmatched(self):
        with self.assertRaises(ValueError):
            validate(template())
        with self.assertRaises(ValueError):
            compare(self.fixtures()[:4])
        for k, v in (("scene_digest", "d"*64), ("internal", [1920, 1200]), ("cap_hz", 60),
                     ("contaminated", True), ("outcome", "FAIL"), ("fidelity", "NOT RUN"),
                     ("csv", "0.csv"), ("sha", "a"*40), ("mode", "pie"), ("screenshot", True),
                     ("target_hz", 0), ("thermal", None), ("gpu", "unknown"), ("vsync", 1)):
            with self.subTest(k=k), self.assertRaises(ValueError):
                compare(self.fixtures(**{k: v}))


if __name__ == "__main__":
    unittest.main()

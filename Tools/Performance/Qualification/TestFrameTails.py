"""Run python -B -m unittest Tools.Performance.Qualification.TestFrameTails"""
import csv
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from .FrameTails import summarize


class FrameTails(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.path = Path(work.name) / "private.csv"

    def profile(self, body, fields="", late="", args=""):
        header = "EVENTS,FrameTime" + fields
        trailer = ('[HasHeaderRowAtEnd],1,[csvid],ABC,[csvmaxfilebytesreached],0,'
                   '[commandline],"private -csvGpuStats -UserDir=Secret '+args+'"\n')
        self.path.write_text(header+"\n"+body+header+late+"\n"+trailer, encoding="utf-8-sig")
        return self.path

    def test_untrimmed_boot_and_route(self):
        p = self.profile("EngineInit/Launch,3000\n"+",10\n"*999+"command secret,65\n",
                         args="-csvCaptureFrames=1001 -csvExecCmds=30:Input.+key W")
        r = summarize(p, expected_id="abc", target=120, boundaries=(1, 951))
        self.assertEqual((r["trim"], r["raw_frames"], r["boot_capture"]), (0, 1001, True))
        self.assertEqual(r["frame_ms"], [3000]+[10]*999+[65])
        a = r["pacing"]
        self.assertEqual([a[k] for k in ("median", "p95", "p99", "p999", "maximum")],
                         [10, 10, 10, 65, 3000])
        self.assertAlmostEqual(a["engine_hz"], 1001000/(3000+9990+65))
        self.assertAlmostEqual(a["low_0_1pct_hz"], 2000/3065)
        self.assertAlmostEqual(a["low_1pct_hz"], 11000/(3065+90))
        self.assertEqual([s["pacing"]["n"] for s in r["segments"]], [1, 950, 50])
        self.assertEqual([e["raw_index"] for e in r["worst_frames"][:3]], [0, 1000, 1])
        self.assertNotIn("secret", json.dumps(r, allow_nan=False).lower())

    def test_scope_coverage_and_late_columns(self):
        p = self.profile(",12,0,0,4096\n,66,8,3,4160,4.2,6\n,12,,0,4050,0,5\n",
                         ",GPUTime,PSO/PSOMisses,TransientMemoryUsedMB",
                         ",Exclusive/GameThread/GarbageCollection,GPU/ShadowDepths")
        r = summarize(p)
        c = r["counters"]
        self.assertEqual((c["GPUTime"]["zeros"], c["GPUTime"]["blank"]), (1, 1))
        self.assertEqual(c["GPUTime"]["stats"]["n"], 1)
        self.assertIsNone(c["GPUTime"]["ms_per_interval"])
        self.assertEqual(c["GPUTime"]["observed_ms"], 8)
        self.assertIsNone(c["GameThreadTime"]["stats"])
        self.assertFalse(c["RenderThreadTime"]["present"])
        self.assertEqual(c["PSO/PSOMisses"]["total"], 3)
        self.assertEqual(c["PSO/PSOMisses"]["stats"]["n"], 3)
        self.assertEqual(c["TransientMemoryUsedMB"]["stats"]["maximum"], 4160)
        self.assertEqual(c["GPU/ShadowDepths"]["blank"], 1)
        self.assertEqual(r["worst_frames"][0]["coincident"]["Exclusive/GameThread/GarbageCollection"], 4.2)
        self.assertEqual(r["pacing"]["low_0_1pct_hz"], 1000/66)

    def test_persistent_is_not_a_delta(self):
        field = "PSOPrecacheCompiling/TotalCompletedPSOPrecompiles"
        r = summarize(self.profile(",14,10,1\n,22,31,0\n,41,31,5\n", ","+field+",GameThread/WandererPose"))
        self.assertEqual(r["counters"][field]["last"], 31)
        self.assertNotIn("total", r["counters"][field])
        pose = r["counters"]["GameThread/WandererPose"]
        self.assertEqual((pose["observed_ms"], pose["ms_per_interval"], pose["stats"]["mean"]), (6, 2, 3))

    def test_negative_pso_sentinel_only_in_hitch_fields(self):
        key = "PSO/PSOMissesOnHitch"
        r = summarize(self.profile(",22,-1\n,16,0\n,15,4\n,10,\n", ","+key))
        c = r["counters"][key]
        self.assertEqual((c["blank"], c["zeros"], c["no_hitch"], c["stats"]["n"]), (1, 1, 1, 2))
        self.assertNotIn(key, r["worst_frames"][0]["coincident"])
        for field, invalid in ((key, -2), ("PSO/PSOMisses", -1)):
            with self.assertRaises(ValueError):
                summarize(self.profile(f",22,{invalid}\n", ","+field))

    def test_ambiguous_shadow_gauge(self):
        key = "ShadowCacheUsageMB"
        report = summarize(self.profile(",16,1,33\n", ","+key, ","+key))
        self.assertEqual(report["excluded_ambiguous"], [key])
        self.assertFalse(report["counters"][key]["present"])
        self.assertNotIn(key, report["worst_frames"][0]["coincident"])
        self.assertEqual(report["pacing"]["median"], 16)
        with self.assertRaises(ValueError):
            summarize(self.profile(",16,1,33\n", ",GameThreadTime", ",GameThreadTime"))

    def test_bad_data(self):
        for dt in ("0", "-1", "nan", "inf", "", "1e-320"):
            with self.subTest(dt=dt), self.assertRaises(ValueError):
                summarize(self.profile(","+dt+"\n"))
        for v in ("-1", "1e999", "NaN", "invalid"):
            with self.assertRaises(ValueError):
                summarize(self.profile(",16,"+v+"\n", ",TransientResourceCreateCount"))
        with self.assertRaises(ValueError):
            summarize(self.profile(",16,2,1\n", ",TransientMemoryUsedMB,TransientMemoryUsedMB"))
        with self.assertRaises(ValueError):
            summarize(self.profile(",16\n"), expected_id="DEF")
        with self.assertRaises(ValueError):
            summarize(self.profile(",16\n", args="-csvExecCmds=2:Shot,3:quit"))
        for b in ((1,), (0,), (True,), (-1,), (0.5,)):
            with self.assertRaises(ValueError):
                summarize(self.profile(",16\n"), boundaries=b)

    def test_event_shots_and_incomplete_metadata(self):
        with self.assertRaises(ValueError):
            summarize(self.profile("Cmd: HighResShot,16\n"))
        for old, new in (("[HasHeaderRowAtEnd]", "[Bad]"), ("reached],0", "reached],1")):
            p = self.profile(",16\n")
            p.write_text(p.read_text(encoding="utf-8-sig").replace(old, new))
            with self.assertRaises(ValueError):
                summarize(p)

    def test_boot_event_size_and_restore(self):
        before = csv.field_size_limit()
        p = self.profile("Region: EngineInit/Launch"+"x"*173286+",3600\n,17\n",
                         args="-csvCaptureFrames=2")
        self.assertEqual(summarize(p)["frame_ms"], [3600, 17])
        self.assertEqual(csv.field_size_limit(), before)
        with self.assertRaisesRegex(ValueError, "Oversized"):
            summarize(self.profile("x"*(1 << 20)+",3600\n"))
        self.assertEqual(csv.field_size_limit(), before)

    def test_active_interval_has_independent_costs(self):
        p = self.profile(",3100,2100,700,500,50\n,20,4,780,800,4\n,17,6,810,800,11\n,55,44,0,0,0\n",
                         ",GameThreadTime,GPUMem/LocalUsedMB,GPUMem/LocalBudgetMB,TextureStreaming/CachedMips")
        r = summarize(p, begin=1, end=3)
        self.assertEqual(r["pacing"]["maximum"], 3100)
        self.assertEqual(r["local_margin_mib"]["minimum"], -200)
        active = r["active"]
        self.assertEqual((active["begin_raw"], active["end_exclusive"]), (1, 3))
        self.assertEqual(active["pacing"]["maximum"], 20)
        self.assertEqual(active["worst_frames"][0]["raw_index"], 1)
        self.assertEqual(active["worst_frames"][0]["coincident"]["GameThreadTime"], 4)
        self.assertEqual(active["counters"]["GameThreadTime"]["ms_per_interval"], 5)
        self.assertEqual(active["counters"]["TextureStreaming/CachedMips"]["stats"]["maximum"], 11)
        self.assertEqual(active["local_margin_mib"]["minimum"], -10)
        self.assertEqual(summarize(p, begin=1)["active"]["local_margin_mib"]["n"], 2)
        for bounds in ((1,1), (True, 2), (0,5), (0,-1), (1.5,2)):
            with self.assertRaises(ValueError):
                summarize(p, begin=bounds[0], end=bounds[1])

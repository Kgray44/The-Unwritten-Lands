"""python -B -m unittest Tools.Performance.Qualification.TestQualification"""
import json
from pathlib import Path
import tempfile
import unittest

from .Capture import audit, builds
from .Compare import compare, template, validate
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

"""Run python -B Tools/Confluence/TestFoamCost.py. Uses in-memory CSVs."""

from io import StringIO
import json
import unittest

if __package__:
    from . import FoamCost as foam
else:
    import FoamCost as foam


HEADER = ("EVENTS,FrameTime,GameThread/StreamFoamTotal,GameThread/StreamFoamTransport,"
          "GameThread/StreamFoamSubmit,StreamFoamProbes,StreamFoamRepeat,StreamFoamLegs")


def profile(*rows, header=HEADER, trim=0, limit=0):
    lines = ["EVENTS,FrameTime", *rows, header,
             f"[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],{limit},[loginid],secret,"
             "[commandline],private -FleckCost -CreekReview -MeasureOutlet"]
    return foam.audit(StringIO("\n".join(lines)), trim)


class FoamTests(unittest.TestCase):
    def test_water_profile_window(self):
        header = "EVENTS,FrameTime,GPUTime,RenderThreadTime,GPUMem/LocalUsedMB,GPUMem/LocalBudgetMB"
        result = profile(",10,30,1,999", ",10,8,2,420.5,0", ",11,0,3,440", ",90,40,4,900",
                         header=header, trim=1)
        times = result["positive_scope_times_ms"]
        self.assertEqual(times["GPUTime"]["n"], 1)
        self.assertEqual(times["RenderThreadTime"]["maximum"], 3)
        memory = result["gpu_memory_mb"]
        self.assertEqual(memory["LocalUsedMB"]["mean"], 430.25)
        self.assertIsNone(memory["LocalBudgetMB"])
        self.assertIsNone(profile(",10")["gpu_memory_mb"]["LocalUsedMB"])

    def test_boundaries_nested_scopes_and_zeros(self):
        result = profile(",90", ",10,.25,.1,.02,8,4,0", ",20,.5,.2,0,2,0,2",
                         ",15,0,0,0,0,0,0", ",60", trim=1)
        self.assertEqual(result["raw_elapsed_s"], .195)
        self.assertEqual(result["elapsed_s"], .045)
        self.assertEqual(result["window_frames"], 3)
        times = result["positive_scope_times_ms"]
        self.assertEqual(times["StreamFoamTotal"]["p50"], .25)
        self.assertEqual(times["StreamFoamTotal"]["peak_frame_index"], 2)
        self.assertEqual(times["StreamFoamTransport"]["maximum"], .2)
        self.assertEqual(times["StreamFoamSubmit"]["n"], 1)
        counts = result["counts_on_active_frames"]
        self.assertEqual(counts["StreamFoamLegs"]["mean"], 1)
        self.assertEqual(counts["StreamFoamRepeat"]["n"], 2)
        self.assertEqual(result["repeat_fraction"], .4)
        self.assertIn("MeasureOutlet", result["context"]["flags"])
        self.assertIn("FleckCost", result["context"]["flags"])
        self.assertNotRegex(json.dumps(result), "private|secret")

    def test_late_columns_and_missing_counters(self):
        result = profile(",10", ",11,.1,,,2", ",12,.2,,,4,3", ",13,.3,,,,0,0")
        times = result["positive_scope_times_ms"]
        self.assertIsNone(times["StreamFoamSubmit"])
        self.assertIsNone(times["GPUTime"])
        self.assertEqual(times["StreamFoamTotal"]["n"], 3)
        self.assertEqual(result["paired_frames"], 1)
        self.assertEqual(result["repeat_fraction"], .75)
        legs = result["counts_on_active_frames"]["StreamFoamLegs"]
        self.assertEqual((legs["n"], legs["maximum"]), (1, 0))
        old = profile(",11", header="EVENTS,FrameTime")
        self.assertIsNone(old["positive_scope_times_ms"]["StreamFoamTotal"])
        self.assertIsNone(old["counts_on_active_frames"]["StreamFoamProbes"])
        self.assertIsNone(old["repeat_fraction"])

    def test_zero_denominator_and_unknown_raw_duration(self):
        result = profile(",", ",10,.1,.05,0,0,0,0", ",10", trim=1)
        self.assertIsNone(result["raw_elapsed_s"])
        self.assertEqual(result["elapsed_s"], .01)
        self.assertIsNone(result["repeat_fraction"])
        self.assertEqual(result["paired_frames"], 1)

    def test_hits_are_measured_independently(self):
        header=HEADER+",StreamFoamHits"
        data=profile(",10,.1,.1,0,10,3,0,4",",10,.1,.1,0,90,1,0,",header=header)
        self.assertEqual(data["cache_frames"],1)
        self.assertEqual(data["hit_fraction"],.4)
        self.assertEqual(data["repeat_fraction"],.04)
        self.assertIsNone(profile(",10,.1,.1,0,10,3,0")["hit_fraction"])
        with self.assertRaises(ValueError):
            profile(",10,.1,.1,0,10,3,0,11",header=header)

    def test_nearest_rank_and_raw_index(self):
        result = profile(*(f",10,{i}" for i in range(100, 0, -1)))
        total = result["positive_scope_times_ms"]["StreamFoamTotal"]
        self.assertEqual([total[k] for k in ("p50", "p95", "p99", "maximum", "peak_frame_index")],
                         [50, 95, 99, 100, 0])

    def test_invalid_or_ambiguous(self):
        for row in (",0", ",", ",10,nan", ",10,-1", ",10,.1,,,1.5", ",10,.1,,,2,3",
                    ",10,.1,,,2,0,inf", ",10,.1,,,2,0,1,extra"):
            with self.subTest(row=row), self.assertRaises(ValueError):
                profile(row)
        for kw in ({"trim": -1}, {"trim": 1}, {"limit": 1},
                   {"header": HEADER + ",StreamFoamTotal"}):
            with self.subTest(kw=kw), self.assertRaises(ValueError):
                profile(",10", **kw)
        with self.assertRaises(ValueError):
            foam.audit(StringIO("EVENTS,FrameTime\n,10\n"), 0)


if __name__ == "__main__":
    unittest.main()

"""Synthetic controls for the post-060 fixed ocean route."""
import unittest
import tempfile
from pathlib import Path

from . import Capture, OutletCost as t
from .TestDrainage import section


def fixture():
    lines = ["LogInit: Command Line: "+t.FLAGS.replace("PORT", "3456").replace("MODE", "")]
    for _ in range(2):
        base = section("outlet")
        lines.extend(["GENESIS_DISCHARGE rate_m3_s=0.23207 sections=685 fit_ms=2.0000", *base[:-1],
                      "GENESIS_OUTLET_GRID added=2147 cache_bytes=70920",
                      "GENESIS_SEA vertices=83339 triangles=165652 depth_m=5.00 build_ms=13.00", base[-1]])
    lines.extend(["GENESIS_RILL recipe (1166, 512.0, 84.0, 5)", "GENESIS_RILL reverse=48 width_cm=140..620",
                  "GENESIS_BED digest="+t.BED, "GENESIS_CHANNEL digest="+t.CHANNEL, "GENESIS_PHOTO clean=1",
                  "GENESIS_FACE selected=3 from=1.000 sea=1.000", "GENESIS_FACE settled=3 air=2.800 swell=1.880",
                  "GENESIS_TIDAL_VIEW face=3 title=Ocean Tempest eye=<Struct 'Vector' (0x0000000000000000) "
                  "{x: 11631.959701, y: -1667.183976, z: 163.000000}> t=10.0100",
                  "Capture started. CSV ID: "+"A"*32, 'CSVEvent "Cmd: CsvProfile STOP" [Frame 599]',
                  "Capture Ended. Writing CSV to file : private", "LogCsvProfiler: Display:   Frames : 600",
                  "GENESIS_TIDAL_COST PASS", "LogExit: Exiting.", "Log file closed, private"])
    return lines[0]+"\n"+"\n".join("[2026.12.17-00.00.00:123][  1]LogTemp: Display: "+x for x in lines[1:])


class Outlet(unittest.TestCase):
    def test_only_dedicated_capture_accepts_write_counts(self):
        with tempfile.TemporaryDirectory() as temp:
            log, profile = Path(temp)/"log", Path(temp)/"profile"
            command = fixture().splitlines()[0].split("Line: ")[1]+" -csvStatCounts"
            text = fixture().replace("-RainAudit", "-RainAudit -csvStatCounts")
            log.write_text(text)
            header = ["EVENTS", *t.COLUMNS, *("View/"+k for k in t.POSE),
                      "COUNTS/GPUMem/RHIThread/LocalUsedMB", "COUNTS/GPUMem/RHIThread/LocalBudgetMB"]
            row = ["", "20", *(["1"]*(len(t.COLUMNS)-1)), *map(str, t.POSE.values()), "1", "1"]
            head, line = ",".join(header)+"\n", ",".join(row)+"\n"
            data = (head+line*599+"Cmd: CsvProfile STOP##12.000000"+line+head+
                    "[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],0,[csvid],"+"A"*32+",[commandline],"+command)
            profile.write_text(data)
            report = t.check(log, profile, False, True)
            self.assertEqual(report["budget_coverage"]["record_counts"], {"one_each": 590})
            with self.assertRaises(ValueError):
                t.check(log, profile, False)
            with self.assertRaises(ValueError):
                Capture.read_csv(profile, stat_counts=True)
            for mutation in (data.replace(" -csvStatCounts", ""), data+" -csvStatCounts",
                             data.replace("COUNTS/", "Other/"), data.replace("RHIThread/LocalUsed", "RHIThread/X")):
                profile.write_text(mutation)
                with self.assertRaises(ValueError):
                    t.check(log, profile, False, True)
            log.write_text(fixture())
            profile.write_text(data)
            with self.assertRaises(ValueError):
                t.check(log, profile, False, True)
            with self.assertRaises(ValueError):
                t.check(log, profile, False)

    def test_bind_mesh_and_timing(self):
        log = fixture()
        self.assertEqual(t.parse(log, False)[2]["sea"][1]["vertices"], 83339)
        coarse = log.replace("-OutletCost", "-CoarseOutlet -OutletCost").replace(
            "2147 cache_bytes=70920", "0 cache_bytes=16").replace("83339 triangles=165652", "81192 triangles=161358")
        self.assertEqual(t.parse(coarse, True)[2]["sea"][0]["added"], 0)
        with self.assertRaises(ValueError):
            t.parse(coarse, False)
        for a, b in (("2147", "2146"), ("165652", "165650"), ("[Frame 599]", "[Frame 601]"),
                     ("-OutletCost", "-CompareJet -OutletCost"), ("settled=3", "settled=2"),
                     ("PASS", "FAIL"), ("0.23207", "0.23208"), (t.BED, t.CHANNEL)):
            with self.subTest(a=a), self.assertRaises(ValueError):
                t.parse(log.replace(a, b, 1), False)

    def test_bound_command_and_staging(self):
        cmd = t.FLAGS.replace("PORT", "3456").replace("MODE", "")
        t.control(' private.uproject" '+cmd+'"', False)
        for flag in ("-CoarseOutlet", "-ShoreRows", "-OutletCost", "-OutletFaces", "-StepReview", "-CompareJet",
                     "-OutletBlendReview", "GENESIS_TIDAL_BLEND", "-OutletLaceReview", "GENESIS_TIDAL_LACE",
                     "-OutletSprayReview", "-OutletSprayAudit", "-HideOutletSpray", "GENESIS_SPRAY_VIEW",
                     "-HardFoamJoin", "GENESIS_FOAM_STRENGTH", "-WaterBeadAudit", "-HideWaterBeads",
                     "GENESIS_BEAD t=0.0000"):
            with self.assertRaises(ValueError):
                Capture.exclude_staging(flag)
            with self.assertRaises(ValueError):
                t.control(cmd+" "+flag, False)
        with self.assertRaises(ValueError):
            Capture.read_csv(Path("unused"), outlet_cost=True)

    def test_all_rows_fixed_and_zero_budget_unknown(self):
        header = ["EVENTS", *t.COLUMNS, *("View/"+k for k in t.POSE)]
        rows = [["", "20", *(["1"]*(len(t.COLUMNS)-1)), *map(str, t.POSE.values())] for _ in range(600)]
        rows[-1][0] = "Cmd: CsvProfile STOP##12.000000"
        rows[250][header.index("GPUMem/LocalBudgetMB")] = "0"
        result = t.summarize(header, rows)
        self.assertEqual(result["valid_budget_pairs"], 589)
        self.assertEqual(result["budget_coverage"]["longest_unknown"]["first_raw"], 250)
        self.assertEqual(result["pacing"]["n"], 590)
        rows[-1][0] = "Cmd: CsvProfile STOP##11.996836"
        self.assertTrue(t.summarize(header, rows)["stop_within_last_interval"])
        rows[40][1] = "10"
        with self.assertRaises(ValueError):
            t.summarize(header, rows)
        rows[40][1] = "20"
        rows[-1][0] = "Cmd: CsvProfile STOP##11.979000"
        with self.assertRaises(ValueError):
            t.summarize(header, rows)
        rows[-1][0] = "Cmd: CsvProfile STOP##12.000000"
        for index, key, bad in ((0, "View/PosZ", "0"), (10, "GPUTime", "nan"), (42, "FrameTime", "0"),
                                (2, "EVENTS", "Shot"), (-1, "EVENTS", "Cmd: CsvProfile STOP##10.000000")):
            cell = header.index(key)
            old, rows[index][cell] = rows[index][cell], bad
            with self.assertRaises(ValueError):
                t.summarize(header, rows)
            rows[index][cell] = old

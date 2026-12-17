"""Verify explicit material, private identity binding and the no-photography condition."""
import json
from pathlib import Path
import tempfile
import unittest

from . import Capture, RainProfile as rain


def fixture():
    uid = "AB"*16
    command = ' '.join([*rain.FLAGS, '-ExecCmds="py CreekReview.py"', "-ModelContextProtocolPort=1111",
                        "-RainDriftTrial"])
    text = "\n".join([
        "LogInit: Command Line: "+command,
        *["GENESIS_ISLAND digest=6670f321 vertices=66049 sample_ms=10"]*2,
        "GENESIS_STORM RainScatter=0.4200", "GENESIS_STORM WaterSpecular=0.2100",
        "GENESIS_GLINT material=M_CreekDrift Relief=1.0000",
        "GENESIS_GLINT material=M_CreekDrift GrainRelief=0.2050",
        "GENESIS_SLATE contrast=0.530 cover=0.780",
        "GENESIS_RILL recipe (1166, 512.0, 84.0, 4)", "GENESIS_RILL reverse=92 width_cm=140..550",
        "GENESIS_BED digest="+rain.BED, "GENESIS_CHANNEL digest="+rain.CHANNEL,
        "GENESIS_PULLBACK case=return along_cm_s=-52.130 aim=<Struct 'Vector' "
        "(0x0123456789ABCDEF) {x: 6593.479707, y: -2799.476551, z: 340.051952}>",
        "GENESIS_FACE selected=3 from=1.000 sea=1.000", "GENESIS_FACE settled=3 air=2.800 swell=1.880",
        "GENESIS_CREEK_FACE slot=3 title=Ocean Tempest rain=0.657 runoff=0.502",
        "Capture started. CSV ID: "+uid, 'CSVEvent "Cmd: CsvProfile STOP" [Frame 359]',
        "GENESIS_RAIN_SERIES 0.6574,0.7906,0.9027,0.9758"+",1.0000"*20,
        "Capture Ended. Writing CSV to file : private", "LogCsvProfiler: Display:   Frames : 360",
        "GENESIS_RAIN_PROFILE PASS material=M_CreekDrift", "LogExit: Exiting.", "Log file closed, now"])
    header = ("EVENTS,FrameTime,GPUTime,GPU/SingleLayerWater,PSO/PSOMisses,"
              "View/PosX,View/PosY,View/PosZ,View/ForwardX,View/ForwardY,View/ForwardZ,"
              "View/UpX,View/UpY,View/UpZ,View/Speed,View/Speed2D\n")
    row = ",11,10,.5,0,6474.2534,-2632.7925,579.4520,.3783,-.5289,-.7597,.4420,-.6179,.6503,0,0\n"
    profile = (header+row*359+"Cmd: CsvProfile STOP##4.100000"+row+header+
               f"[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],0,[csvid],{uid},[commandline],{command}\n")
    return uid, text, profile


class Rain(unittest.TestCase):
    def test_regular_camera_including_both_trimmed_ends(self):
        _, log, profile = fixture()
        header, *rows = [line.split(",") for line in profile.splitlines()[:361]]
        self.assertEqual(rain.fixed_view(header, rows)["stationary_rows"], 360)
        for j in (0, 123, 359):
            for field in rain.RETURN_VIEW:
                i = header.index("View/"+field)
                old = rows[j][i]
                for wrong in ("", "nan", "inf", str(float(old)+.0001)):
                    rows[j][i] = wrong
                    with self.assertRaises(ValueError):
                        rain.fixed_view(header, rows)
                rows[j][i] = old
        for malformed in (header[:-1], header+["View/PosX"]):
            with self.assertRaises(ValueError):
                rain.fixed_view(malformed, rows)
        for changed in ("6593.479708", "0"):
            with self.assertRaises(ValueError):
                rain.parse(log.replace("6593.479707", changed))

    def test_ring_trials_have_no_saved_alias(self):
        uid, log, _ = fixture()
        for bound in ("Age", "Fixed"):
            flag = "-Ring"+bound+"Trial"
            material = "M_CreekRing"+bound
            trial = log.replace("-RainDriftTrial", flag).replace("M_CreekDrift", material)
            self.assertEqual(rain.parse(trial), (uid, flag))
            for bad in (trial.replace(material, "M_CreekFacets", 1),
                        trial.replace(flag, flag+" -FacetSaved"),
                        trial.replace(flag, flag.replace("Trial", "Saved"))):
                with self.assertRaises(ValueError):
                    rain.parse(bad)

    def test_fixed_seconds_and_clipped_peak(self):
        header = ["EVENTS", "FrameTime", "GPUTime", rain.WATER, "RenderThreadTime"]
        rows = [["private", str(390-i), "8", str(1+i//30), ""] for i in range(360)]
        rows[-1][0] = "Cmd: CsvProfile STOP##4.100000"
        report = rain.windows(header, rows)
        self.assertEqual([b["medians"][rain.WATER] for b in report["inner_seconds"]], list(range(2, 12)))
        self.assertEqual(report["peak_raw"], 5)
        self.assertEqual([v["raw"] for v in report["peak_context"]], [5, 6, 7])
        self.assertIsNone(report["peak_context"][0]["counters"]["RenderThreadTime"])
        self.assertNotIn("private", json.dumps(report))

    def test_facets_drift_and_angle_are_distinct(self):
        uid, log, _ = fixture()
        trial = log.replace("-RainDriftTrial", "-FacetTrial").replace("M_CreekDrift", "M_CreekFacets")
        self.assertEqual(rain.parse(trial), (uid, "-FacetTrial"))
        self.assertEqual(rain.parse(trial.replace("-FacetTrial", "-FacetSaved")), (uid, "-FacetSaved"))
        for bad in (trial.replace("M_CreekFacets", "M_CreekDrift", 1),
                    trial.replace("-FacetTrial", "-FacetTrial -CreekOverhead"),
                    trial.replace("-FacetTrial", "-FacetSaved -RainDriftTrial")):
            with self.assertRaises(ValueError):
                rain.parse(bad)

    def test_require_the_observed_route(self):
        uid, text, _ = fixture()
        self.assertEqual(rain.parse(text), (uid, "-RainDriftTrial"))
        for old, new in (("slot=3", "slot=1"), ("M_CreekDrift", "None"), ("0.9758", "0.9757"),
                         ("-RainDriftTrial", "-StormGlintTrial"), ("-RainDriftTrial", ""),
                         ("-ReachAudit", "-ReachAudit -CreekRainSequence"), ("-fps=30", "-fps=60"),
                         ("-CoastShots", '"-CoastShots -FaceShots"'), ("PASS material", "FAIL material"),
                         ("GENESIS_BED", "LogScreenshot: taken\nGENESIS_BED"), ("359", "358"),
                         ("-RainAudit", "-RainAudit -Other=-CreekRainTrial"), (rain.CHANNEL, rain.BED)):
            with self.subTest(change=old), self.assertRaises(ValueError):
                rain.parse(text.replace(old, new, 1))

    def test_bind_profile_without_general_screenshot_exemption(self):
        uid, text, profile = fixture()
        with tempfile.TemporaryDirectory() as root:
            log, csv = Path(root)/"rain.log", Path(root)/"rain.csv"
            log.write_text(text)
            csv.write_text(profile)
            seen = set()
            result = rain.check(log, csv, seen)
            self.assertEqual(result["counters"][rain.WATER]["reported"]["median"], .5)
            self.assertEqual(result["counters"]["PSO/PSOMisses"]["sum"], 0.)
            self.assertIsNone(result["counters"]["PSO/PSOComputeMisses"])
            self.assertEqual(result["view"], dict(route="v4-return", stationary_rows=360, fields=11))
            for private in (uid, "private", rain.BED, "0123456789ABCDEF", "6474.2534", "6593.479707"):
                self.assertNotIn(private, json.dumps(result))
            with self.assertRaises(ValueError):
                rain.check(log, csv, seen)
            with self.assertRaises(ValueError):
                Capture.read_csv(csv)
            with self.assertRaises(ValueError):
                Capture.read_csv(csv, rain_profile=True)
            for old, new in ((uid, "CD"*16), ("RainDriftTrial", "RainDriftSaved"), ("-CoastShots", "-CoastShots -FaceShots"),
                             ("STOP", "STOP;Cmd: Shot"), (",11,10,", "Cmd: HighResShot,11,10,"),
                             (",.5,", ",nan,"), (",.5,", ",0,"), (",.5,", ",,"),
                             ("6474.2534", "6474.2535")):
                csv.write_text(profile.replace(old, new))
                with self.subTest(change=old), self.assertRaises(ValueError):
                    rain.check(log, csv, set())

"""Synthetic fixed-camera receipts and negative controls for the isolated bead observer."""
from pathlib import Path
import tempfile
import unittest

from . import Capture, OutletCost, RainFrames, SurfaceDemand as t
from .TestOutletCost import fixture
from .TestRainFrames import START, stamp
from .TestWetRain import record


def row(arm="visible", **changes):
    wet = arm != "zero"
    r = dict.fromkeys(t.FIELDS, 0)
    r.update(Arm=1+t.ARMS.index(arm), Slots=32, LoopMs=.04)
    if wet:
        r.update(Due=2, Issued=2, Probes=2, Hits=1, Before=8, After=8, Eligible=8, Expired=2,
                 Submitted=8 if arm == "visible" else 0, Rate=108)
    r.update(changes)
    return [str(r[k]) for k in t.FIELDS]


def capture(arm):
    wet = arm != "zero"
    text = fixture().replace("-RainAudit", "-RainAudit -SurfaceDemand="+arm)
    command = text.splitlines()[0].split("Line: ")[1]
    lines = text.splitlines()
    i = next(i for i, line in enumerate(lines) if "Capture started." in line)
    records = [stamp(994, 0), record(994, 0, 1, 2*wet, wet*1, 0, 2*wet), START]
    for n in range(120, 601, 120):
        records.append(record(993+n, 0, n, 2*n*wet, n//2*wet, n//2*wet, 10*wet))
    records.append('[2026.12.17-01.02.04:110][594]LogCsvProfiler: Display: CSVEvent "Cmd: CsvProfile STOP" [Frame 599]')
    text = "\n".join(lines[:i]+records+lines[i+2:])
    columns = ["EVENTS", *OutletCost.COLUMNS, *("View/"+k for k in OutletCost.POSE), *RainFrames.FIELDS, *t.COLUMNS]
    data = ["", "20", *(["1"]*(len(OutletCost.COLUMNS)-1)), *map(str, OutletCost.POSE.values()),
            "1", ".1", "0", *row(arm)]
    head, line = ",".join(columns)+"\n", ",".join(data)+"\n"
    return text, (head+line*599+"Cmd: CsvProfile STOP##12.000000"+line+head+
                  "[HasHeaderRowAtEnd],1,[csvmaxfilebytesreached],0,[csvid],"+"A"*32+",[commandline],"+command)


class Demand(unittest.TestCase):
    def read(self, text, csv, arm="visible", **kwargs):
        with tempfile.TemporaryDirectory() as tmp:
            log, profile = Path(tmp)/"run.log", Path(tmp)/"profile.csv"
            log.write_text(text, encoding="utf-8")
            profile.write_text(csv, encoding="utf-8")
            return OutletCost.check(log, profile, False, surface=arm, **kwargs)

    def test_end_to_end(self):
        for arm in t.ARMS:
            report = self.read(*capture(arm), arm)
            windows = report["rain_frames"]["water"]["standalone"]["windows"]
            self.assertEqual(len(windows), 3)
            self.assertEqual(windows[0]["first_raw"], 119)
            self.assertEqual(windows[0]["last_raw"], 238)
            self.assertEqual(windows[0]["counts"]["probes"], 240 if arm != "zero" else 0)
            self.assertEqual(windows[0]["rain_prepare_ms"]["n"], 120)
            r = report["surface_demand"]
            self.assertEqual((r["arm"], r["checked_intervals"], r["retained"]), (arm, 4, 590))
            self.assertEqual(r["totals"]["probes"], 1180 if arm != "zero" else 0)
            self.assertEqual(r["totals"]["submitted"], 4720 if arm == "visible" else 0)
            self.assertEqual(r["per_update"]["loop_ms"]["p99"], .04)

    def test_identity(self):
        log, csv = capture("visible")
        with self.assertRaises(ValueError):
            Capture.exclude_staging("-SurfaceDemand=hidden")
        for text, data, arm in ((log, csv, None), (log, csv, "hidden"),
                                (log.replace("=visible", "=hidden"), csv, "visible"),
                                (log, csv.replace("=visible", "=zero"), "visible"),
                                (log, csv+" -SurfaceDemand=visible", "visible"),
                                (log, csv.replace("GenesisSurfaceRate", "GenesisSurfaceHits"), "visible"),
                                (log, csv.replace("GenesisSurfaceRate", "GenesisSurfaceOther"), "visible"),
                                (log, csv.replace("GenesisSurface", "Control"), "visible")):
            with self.assertRaises(ValueError):
                self.read(text, data, arm)
        for kw in (dict(rain_trial="both"), dict(stat_counts=True)):
            with self.assertRaises(ValueError):
                self.read(log, csv, **kw)

    def test_check_intermediate_reports_even_when_endpoints_match(self):
        log, csv = capture("hidden")
        for a, b in (("probes=480", "probes=479"), ("ocean=120", "ocean=121"),
                     ("peak_beads=10", "peak_beads=9"), ("[233]", "[234]")):
            self.assertIn(a, log)
            with self.assertRaises(ValueError):
                self.read(log.replace(a, b, 1), csv, "hidden")

    def test_capacity_and_ticket_losses_are_distinct(self):
        def read(**changes):
            return list(t.observations([*t.COLUMNS, "GenesisRainPrepareMs"],
                                       [row(**changes)+["1"]]*11, "visible"))[0]
        v = read(Due=6, Issued=4, Slots=11)
        self.assertEqual((v["cap_loss"], v["slot_loss"]), (2, 2))
        v = read(Slots=9, Hits=0, Probes=0, Expired=0)
        self.assertEqual((v["cap_loss"], v["slot_loss"]), (0, 2))
        v = read(Due=7, Issued=4, Probes=4)
        self.assertEqual((v["cap_loss"], v["slot_loss"]), (3, 0))
        # Falling spare capacity can retire an old bead via either exit.
        h = [*t.COLUMNS, "GenesisRainPrepareMs"]
        first = row(Hits=0, Probes=0, Before=11, Evicted=1, Slots=8)
        self.assertEqual(list(t.observations(h, [first+["1"]]+[row()+["1"]]*10, "visible"))[0]["evicted"], 1)

    def test_impossible_counts_and_timers(self):
        for bad in (dict(Arm=1), dict(Rate=107), dict(Due=29), dict(Issued=3), dict(Probes=3),
                    dict(Probes=1), dict(Hits=3), dict(Slots=9), dict(Slots=33), dict(Expired=-1),
                    dict(Expired=1, Evicted=1), dict(Before=9, Expired=3), dict(After=7),
                    dict(Eligible=9, Submitted=9), dict(Submitted=7), dict(Due=2.3), dict(LoopMs="nan"),
                    dict(LoopMs=1.1), dict(LoopMs=""), dict(Rate="inf")):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                list(t.observations([*t.COLUMNS, "GenesisRainPrepareMs"], [row(**bad)+["1"]]*12, "visible"))
        for arm, bad in (("hidden", dict(Submitted=1)), ("zero", dict(Due=1, Issued=1, Probes=1))):
            with self.assertRaises(ValueError):
                list(t.observations([*t.COLUMNS, "GenesisRainPrepareMs"], [row(arm, **bad)+["1"]]*12, arm))

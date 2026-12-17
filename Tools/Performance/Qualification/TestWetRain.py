import unittest

from . import RainFrames as reader
from .TestRainFrames import H, START, stamp


def record(frame, mode, n, probes, creek, ocean, peak):
    prefix = f"[2026.12.17-01.02.03:111][{frame%1000:3d}]LogTemp: Display: GENESIS_RAIN_"
    return (prefix+f"COST view=L_Windward frames={n} peak_quads=13 capacity=2048 "
            "mean_ms=1.0000 peak_ms=1.5000 submit_mean_ms=0.1000 submit_peak_ms=0.1200 ground=3 character=0\n"
            +prefix+f"WATER mode={mode} frames={n} probes={probes} creek={creek} ocean={ocean} peak_beads={peak}")


def case():
    rows = [["20", "0", "0", "0"] for _ in range(155)]
    for i in range(6, len(rows)):
        rows[i] = ["20", "1" if i == 6 else "2", ".1" if i == 6 else ".2", str(int(i <= 7))]
    end = '[2026.12.17-01.02.04:110][149]LogCsvProfiler: Display: CSVEvent "Cmd: CsvProfile STOP" [Frame 154]'
    return "\n".join([START, stamp(1001, 3), record(1001, 3, 1, 2, 1, 0, 2),
                      stamp(1002, 2), record(1002, 2, 1, 0, 0, 0, 0),
                      record(1120, 3, 120, 332, 51, 25, 32), record(1121, 2, 120, 297, 0, 0, 0), end]), rows


class Beads(unittest.TestCase):
    def test_slot_conservation(self):
        from . import WetRain
        log, rows = case()
        def triple(line):
            if "GENESIS_RAIN_WATER" not in line:
                return line
            tag, mode, n, probes, _, _, _ = map(int, WetRain.WATER.fullmatch(line).groups())
            blocked = 3 if mode == 3 and n > 1 else 0
            return (line+"\n"+line.split("WATER")[0]+f"SLOTS mode={mode} frames={n} "
                    f"tickets={probes+blocked} blocked={blocked} recoverable={min(1, blocked)}")
        text = "\n".join(triple(line) for line in log.splitlines())
        report = reader.analyze(text, H, rows, paired=True, water=True)["water"]
        self.assertEqual(report["peer"]["interval"]["tickets"], 333)
        self.assertEqual(report["peer"]["last"]["blocked"], 3)
        self.assertEqual(report["peer"]["last"]["recoverable_pairs"], 1)
        self.assertEqual(report["host"]["interval"]["tickets"], 297)
        for a, b in (("SLOTS mode=3", "SLOTS mode=2"), ("recoverable=1", "recoverable=4"),
                     ("SLOTS mode=3 frames=120", "SLOTS mode=3 frames=119"), ("tickets=335", "tickets=336"),
                     ("tickets=335 blocked=3", "tickets=533 blocked=201"), ("SLOTS", "slot"),
                     ("[120]LogTemp: Display: GENESIS_RAIN_SLOTS", "[121]LogTemp: Display: GENESIS_RAIN_SLOTS")):
            self.assertIn(a, text)
            with self.subTest(a=a), self.assertRaises(ValueError):
                reader.analyze(text.replace(a, b, 1), H, rows, paired=True, water=True)
        with self.assertRaises(ValueError):
            reader.analyze(log+"\n-SettlePair", H, rows, paired=True)
        with self.assertRaises(ValueError):
            WetRain.slot_records(text+"\nGENESIS_RAIN_SLOTS", {2, 3})

    def test_tidal_receipts_are_not_timing(self):
        from . import WetRain
        cost = record(1, 0, 1, 2, 1, 0, 2)
        stamp_line = cost.split("COST")[0]
        text = "\n".join(["LogInit: Command Line: -unattended -CreekReview -RainAudit -OutletFaces "
                          "-OutletSaved -Deterministic -CoastShots -benchmark -fps=60 -OutletSprayReview -OutletSprayAudit",
                          *["GENESIS_TIDAL_VIEW face="+str(i) for i in range(5)], cost,
                          stamp_line+"SLOTS mode=0 frames=1 tickets=2 blocked=0 recoverable=0",
                          "GENESIS_TIDAL_FACES PASS", "Log file closed,"])
        self.assertIsNone(WetRain.tidal_review(text)["timing"])
        for a, b in (("-benchmark", "-benchmark -HideWaterBeads"), ("face=4", "face=3"),
                     ("-CoastShots", "-OutletCost"), ("PASS", "FAIL")):
            with self.assertRaises(ValueError):
                WetRain.tidal_review(text.replace(a, b))

    def test_role_reports_and_enclosed_deltas(self):
        log, rows = case()
        report = reader.analyze(log, H, rows, paired=True, water=True)["water"]
        self.assertEqual(report["host"]["last"]["probes"], 297)
        self.assertEqual(report["host"]["last"]["peak_beads"], 0)
        self.assertNotIn("windows", report["host"])
        self.assertNotIn("windows", report["peer"])
        self.assertEqual(report["peer"]["last"]["peak_beads"], 32)
        self.assertEqual(report["peer"]["first"]["raw"], 6)
        self.assertEqual(report["peer"]["last"]["raw"], 125)
        self.assertEqual(report["peer"]["interval"], dict(frames=119, probes=330, creek=50, ocean=25,
                                                        ground=0, character=0))
        self.assertEqual(report, reader.analyze(log, H, rows, paired=True)["water"])

    def test_requirements_and_bad_receipts(self):
        log, rows = case()
        for old, new in (("probes=332", "probes=479"), ("probes=332", "probes=70"),
                         ("creek=51", "creek=0"), ("peak_beads=32", "peak_beads=33"),
                         ("peak_beads=0", "peak_beads=2"), ("WATER mode=2", "WATER mode=3"),
                         ("mode=2 frames=1 ", "mode=2 frames=3 "), ("frames=120", "frames=240"),
                         ("COST view=L_Windward", "COST view=other"), ("ground=3", "ground=5"),
                         ("[120]LogTemp", "[118]LogTemp"), ("COST", "GONE"),
                         ("capacity=2048 mean", "capacity=4096 mean"), ("WATER", "HIDDEN"),
                         (record(1120, 3, 120, 332, 51, 25, 32), "")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                reader.analyze(log.replace(old, new, 1), H, rows, paired=True)
        with self.assertRaises(ValueError):
            reader.analyze(log.replace("GENESIS_RAIN_WATER", "REMOVED"), H, rows, paired=True, water=True)
        with self.assertRaises(ValueError):
            reader.analyze(log, H, rows, paired=True, trial="both")

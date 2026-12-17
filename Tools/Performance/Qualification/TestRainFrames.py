import json
import unittest
from . import RainFrames as t

H = ["FrameTime", *t.FIELDS]
START = "[2026.12.17-01.02.03:110][995]LogCsvProfiler: Display: Capture started. CSV ID: "+"A"*32
END = '[2026.12.17-01.02.04:110][ 14]LogCsvProfiler: Display: CSVEvent "Cmd: CsvProfile STOP" [Frame 19]'


def stamp(frame, mode, sample=1, old=0, capacity=2048, quads=4, prep=1., submit=.1):
    return (f"[2026.12.17-01.02.03:111][{frame%1000:3d}]LogTemp: Display: GENESIS_RAIN_FRAME frame={frame} "
            f"mode={mode} sample={sample} quads={quads} old_capacity={old} capacity={capacity} "
            f"prepare_ms={prep:.4f} submit_ms={submit:.4f} total_ms={prep+submit:.4f}")


def pair():
    rows = [["20", "0", "0", "0"] for _ in range(20)]
    rows[5][0] = "64"
    rows[6] = ["25", "1", ".1", "1"]
    rows[7] = ["21", "2.5", ".6", "1"]
    rows[8] = ["23", "1.5", ".3", "0"]
    return "\n".join([START, stamp(1001, 3), stamp(1002, 2), END]), rows


class RainFrames(unittest.TestCase):
    def test_guarded_world_attribution(self):
        log, rows = pair()
        h = H+["GenesisRainTrial"]+["GenesisRain"+role+key for role in ("Host", "Peer") for key in t.MEASURES]
        off = ["0"]*5
        first = ["1", "100", "4", "1", ".1"]
        follow = ["1", "125", "5", "1.5", ".5"]
        r = [row+["0"]+off+off for row in rows]
        r[6] = rows[6]+["4"]+off+first
        r[7] = rows[7]+["4"]+first+follow
        r[8] = rows[8]+["4"]+follow[:-1]+[".3"]+off
        result = t.analyze(log, h, r, paired=True, trial="both")["per_world_counts"]
        self.assertEqual((result["one_active"], result["two_active"]), (2, 1))
        self.assertEqual(result["retained"]["host"]["floors"], 225)
        self.assertEqual(result["retained"]["peer"]["quads"], 9)
        for requested in (None, "unknown", "control", "below", "fade"):
            with self.assertRaises(ValueError):
                t.analyze(log, h, r, paired=True, trial=requested)
        for header in (h[:-1], h+h[-1:], h+["GenesisRainSoloUpdates"], H):
            with self.assertRaises(ValueError):
                t.analyze(log, header, r, paired=True, trial="both")
        for i, j, value in ((6, 4, "0"), (1, 4, "4"), (7, 5, "2"), (6, 6, "1"), (6, 11, "7201"),
                            (7, 6, ".1"), (7, 7, "5"), (7, 9, "nan"), (8, 7, "7649"), (8, 8, "1.49"),
                            (6, 10, "0"), (7, 12, "-1"), (7, 14, "inf")):
            bad = [row.copy() for row in r]
            bad[i][j] = value
            with self.subTest(i=i, j=j), self.assertRaises(ValueError):
                t.analyze(log, h, bad, paired=True, trial="both")
        for value in ("2049", "7648"):
            r[8][7] = value
            with self.assertRaises(ValueError):
                t.analyze(log, h, r, paired=True, trial="both")
        r[8][7] = "5"
        r[8][1] = r[8][8] = "4"
        with self.assertRaises(ValueError):
            t.analyze(log, h, r, paired=True, trial="both")
        for sample in (2, 3):
            event = stamp(1003, 2, sample, 2048, 2048, 5, 4., .3)
            marked = log.replace(END, event+"\n"+END)
            if sample == 2:
                self.assertEqual(t.analyze(marked, h, r, paired=True, trial="both")["logged"], 3)
            else:
                with self.assertRaises(ValueError):
                    t.analyze(marked, h, r, paired=True, trial="both")
        r[8][1] = r[8][8] = "1.5"
        r[7][5:] = follow+first
        with self.assertRaises(ValueError):
            t.analyze(log, h, r, paired=True, trial="both")

    def test_observed_standalone(self):
        log = "\n".join([stamp(990, 0), START, END])
        rows = [["22", "1", ".1", "0", "1", "1", "100", "50", "1", ".1"] for _ in range(20)]
        h = H+["GenesisRainTrial"]+["GenesisRainSolo"+k for k in t.MEASURES]
        result = t.analyze(log, h, rows, paired=False, trial="control")["per_world_counts"]
        self.assertEqual(result["retained"]["standalone"]["floors"], 1000)
        self.assertEqual(result["one_active"], 10)
        with self.assertRaises(ValueError):
            t.analyze("", h[4:], rows, paired=False)

    def test_accumulated_work_and_distinct_events(self):
        log, rows = pair()
        result = t.analyze(log, H, rows, paired=True, release=(6, 9))
        self.assertEqual([e["role"] for e in result["first_events"]], ["peer", "host"])
        self.assertEqual(result["first_events"][1]["total_ms"], 1.1)
        self.assertAlmostEqual(result["released"]["combined_ms"]["maximum"], 3.1)
        self.assertEqual(result["retained"]["zero"], 7)
        self.assertIsNone(result["retained"]["work_on_worst_ms"])
        self.assertIsNone(result["per_world_counts"])
        self.assertNotIn("AAAA", json.dumps(result))

    def test_standalone_pre_capture_and_wrapped_frame(self):
        log = "\n".join([stamp(990, 0), START, stamp(1003, 0, 14, 2048, 2048, 30, 4.), END])
        rows = [["22", "1", ".1", "0"] for _ in range(20)]
        rows[8][1] = "4"
        result = t.analyze(log, H, rows, paired=False)
        self.assertEqual([e["raw"] for e in result["first_events"]], [None, 8])
        self.assertEqual(result["retained"]["rebuilds"], 0)
        rows[8][1] = "5"
        with self.assertRaises(ValueError):
            t.analyze(log, H, rows, paired=False)

    def test_fail_on_conflicting_receipts(self):
        log, rows = pair()
        for old, new in (("mode=3", "mode=2"), ("sample=1", "sample=2"), ("frame=1002", "frame=1001"),
                         ("quads=4", "quads=2100"), ("[ 14]", "[ 13]"), ("total_ms=1.1000", "total_ms=1.3"),
                         (stamp(1001, 3), ""), (stamp(1001, 3), stamp(1001, 3)+"\n"+stamp(1001, 3))):
            with self.subTest(new=new), self.assertRaises(ValueError):
                t.analyze(log.replace(old, new), H, rows, paired=True)
        for i, j, value in ((7, 1, "0.01"), (7, 3, "0"), (7, 3, "0.5"), (0, 1, "nan"),
                            (9, 2, "0.1"), (6, 1, ""), (11, 3, "1"), (19, 0, "inf")):
            bad = [r.copy() for r in rows]
            bad[i][j] = value
            with self.assertRaises(ValueError):
                t.analyze(log, H, bad, paired=True)

    def test_missing_slow_update(self):
        log, rows = pair()
        rows[8][1] = "8.1"
        with self.assertRaises(ValueError):
            t.analyze(log, H, rows, paired=True)
        log = "\n".join([stamp(990, 0), START, END])
        rows = [["22", "1", ".1", "0"] for _ in range(20)]
        rows[7][1] = "4"
        with self.assertRaises(ValueError):
            t.analyze(log, H, rows, paired=False)

    def test_legacy_and_partial_inputs(self):
        log, rows = pair()
        self.assertIsNone(t.analyze("", ["FrameTime"], rows, paired=True))
        for header in (["FrameTime"], H[:-1], H+H):
            with self.assertRaises(ValueError):
                t.analyze(log, header, rows, paired=True)
        with self.assertRaises(ValueError):
            t.analyze("", ["FrameTime"], rows, paired=False, required=True)

    def test_valid_growth(self):
        log, rows = pair()
        rows[9] = ["20", "1", ".1", "1"]
        receipt = stamp(1004, 3, 4, 2048, 4096, 2100)
        changed = log.replace(END, receipt+"\n"+END)
        self.assertEqual(t.analyze(changed, H, rows, paired=True)["retained"]["rebuilds"], 3)
        with self.assertRaises(ValueError):
            t.analyze(changed.replace("quads=2100","quads=2000"), H, rows, paired=True)

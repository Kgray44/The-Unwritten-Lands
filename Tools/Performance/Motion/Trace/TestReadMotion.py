"""In-memory ULMotion fixtures. No user profiles required."""
import json
import re
import unittest

if __package__:
    from . import MotionPatch, ReadMotion as motion
else:
    import MotionPatch
    import ReadMotion as motion


def profile(*frames, flags="-MotionTrace -csvCategories=GPUMem,ULMotion"):
    names = list(dict.fromkeys(k for row in frames for k in row))
    start = "EVENTS,FrameTime,COUNTS/ULMotion/GameThread/TickCalls"
    end = ",".join([start] + ["ULMotion/" + n for n in names])
    rows = [",".join(["private,16,999"] + [str(row.get(n, 0)) for n in names]) for row in frames]
    return "\r\n".join([start, *rows, end,
                        "[HasHeaderRowAtEnd],1,[loginid],private,[commandline],private " + flags])


class MotionReaderTests(unittest.TestCase):
    def test_schema_matches_sites(self):
        sources = "".join(MotionPatch.generate(probe=name) for name in MotionPatch.BLOBS)
        self.assertEqual(set(re.findall(r"UL_MOTION_COUNT\((\w+),", sources)) - {"Tag"},
                         set(motion.COUNTERS))
        self.assertEqual(set(re.findall(r"UL_MOTION_(?:BEGIN|SCOPE)\((UL_\w+)\)", sources)),
                         set(motion.SCOPES))

    def test_shared_views_and_positive_only(self):
        timer = "GameThread/UL_SprayUpdate"
        pair = dict(TickCalls=2, SprayTicks=2, RainCalls=2, RainCreates=1, RainUpdates=1,
                    RainSubmittedQuads=4096, RainWrittenQuads=3000, SprayUpdates=2,
                    SpraySubmittedQuads=1280, SprayWrittenQuads=41, SprayCreates=1)
        data = profile({}, pair, {**pair, timer: .5}, {**pair, timer: 1.5}, {}, {})
        result = motion.audit(data, 1)
        self.assertEqual(result["frames"], 4)
        self.assertNotIn("private", json.dumps(result))
        counts = result["process_counters"]
        self.assertEqual(counts["TickCalls"], dict(total=6, positive_frames=3, column_frames=4))
        self.assertEqual(counts["RainSubmittedQuads"]["total"], 12288)
        self.assertEqual(counts["SprayWrittenQuads"]["total"], 123)
        self.assertNotIn("FootfallCalls", counts)
        self.assertEqual(result["positive_game_thread_ms"]["UL_SprayUpdate"],
                         dict(n=2, median=1, p95=1.5, p99=1.5, maximum=1.5))

    def test_late_column_and_zero_written(self):
        dry = dict(TickCalls=1, SprayTicks=1, RainCalls=1)
        wet = dict(**dry, RainUpdates=1, RainSubmittedQuads=64, RainWrittenQuads=0)
        data = profile(dry, wet).replace("1,1,1,0,0,0\r\n", "1,1,1\r\n")
        counts = motion.audit(data, 0)["process_counters"]
        self.assertEqual(counts["RainWrittenQuads"], dict(total=0, column_frames=1, positive_frames=0))

    def test_missing_or_all_zero_is_unmeasured(self):
        for data in (profile({}, flags="-WakeProfile"), profile({"TickCalls": 0})):
            result = motion.audit(data, 0)
            self.assertEqual(result["status"], "NOT RUN")
            self.assertEqual(result["positive_game_thread_ms"], {})
            self.assertEqual(result["process_counters"], {})

    def test_reject_invalid_metrics(self):
        rain = dict(TickCalls=1, SprayTicks=1, RainCalls=1, RainUpdates=1, RainSubmittedQuads=2048)
        for row in (rain, dict(**rain, RainWrittenQuads=2049), dict(TickCalls=1, SprayUpdates=1),
                    dict(FootfallCalls=1, FootfallInRange=1, FootfallEmitted=53),
                    dict(TickCalls=1, SprayTicks=1, EmitterCalls=1, SprayBursts=5),
                    {"TickCalls": 1, "GameThread/UL_SprayUpdate": .12},
                    {"TickCalls": 1, "GameThread/UL_SpindriftTick": "nan"}, {"TickCalls": -1},
                    {"TickCalls": .1}, {"TickCalls": 1, "Unknown": 1}):
            with self.subTest(row=row), self.assertRaises(ValueError):
                motion.audit(profile(row), 0)

    def test_reject_malformed_and_screenshots(self):
        good = profile(dict(TickCalls=1))
        for data in (good.replace("-MotionTrace", ""), good + " -CoastShots", good + " -FaceShots",
                     good + ' -ExecCmds="HighResShot 2"', good + " -WakeShots", good + "\r\nextra",
                     good.replace("ULMotion/TickCalls", "ULMotion/TickCalls,ULMotion/TickCalls"),
                     good.replace("[commandline]", "[csvmaxfilebytesreached],1,[commandline]"),
                     good.replace(",16,", ",inf,"), good.replace("AtEnd", "Missing"), "\n" * 24_101):
            with self.assertRaises(ValueError):
                motion.audit(data, 0)
        with self.assertRaises(ValueError):
            motion.audit(good, 1)


if __name__ == "__main__":
    unittest.main()

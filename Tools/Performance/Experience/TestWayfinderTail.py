import math
import unittest

from . import WayfinderTail as tail


def report(frames, phase="stop", photo=False, first=1, menu=(), shots=()):
    data = list(enumerate(frames, first))[-512:]
    n = len(data)
    slow = sorted(data, key=lambda p: -p[1])[:(n+99)//100]
    mean = 1000*n/math.fsum(x for _, x in data)
    low = 1000*len(slow)/math.fsum(x for _, x in slow)
    lines = [f"GENESIS_FRAME_WINDOW phase={phase} frames={n} mean_fps={mean:.3f} low_fps={low:.3f} "
             f"tail={len(slow)} photo={int(photo)}"]
    for key, ms in slow:
        lines.append(f"GENESIS_SLOW_FRAME phase={phase} id={key} ms={ms:.4f} "
                     f"menu={int(key in menu)} photo={int(key in shots)}")
    return "\n".join("LogTemp: Display: "+line for line in lines)+"\n"


CLOSE = "Log file closed, 2000.01.01\n"


class TestWayfinderTail(unittest.TestCase):
    def test_reject_impossible_overlap_or_trailing_records(self):
        before = report([200], "before_menu")
        for bad in (before+report([10, 10])+CLOSE,
                    before+report([200, 10]).replace("mean_fps=9.524", "mean_fps=3.000")+CLOSE,
                    report([10]).replace("LogTemp: Display:", "Embedded text:")+CLOSE,
                    report([10])+CLOSE+"later log\n"):
            with self.assertRaises(ValueError):
                tail.parse(bad)
        self.assertIsNotNone(tail.parse(before+report([200, 15])+CLOSE))

    def test_walk_review_only_after_stop(self):
        parts = ["LogInit: Command Line: /Game/UnwrittenLands/Worlds/Maps/L_Windward -game -unattended "
                 "-RenderOffscreen -windowed -ResX=1536 -ResY=864 -nosplash -NoSound -NoLiveCoding -NoP4 "
                 "-NoRestoreOpenAssets -NoSourceControl -NoAutoRecompile -ModelContextProtocolPort=1 "
                 "-NoThrottling -WayfinderReview -WayfinderMeter -WalkTiming -WaymarkTest -SaveToUserDir "
                 "-UserDir=isolated -abslog=fixture.log",
                 "EMBODY_HAIR bound mesh=SM_WrenFace finish=M_ChestnutFace guides=336",
                 "GENESIS_OUTFIT Wren Ridge Welt role=3"]
        for i, sec in enumerate((0, 1, 11, 12, 13, 14)):
            page = [0, 27, -1, 0, 27, 27][i]
            focus = [0, 0, -1, 0, 8, 8][i]
            parts.append(f"[2026.01.01-12.00.{sec:02}:000][  1]LogTemp: Display: WAYFINDER step={i} "
                         f"page={page} focus={focus} keyboard={int(i!=2)} cursor={int(i!=2)} pause={int(i>=3)}")
            if i == 2:
                parts.append("WAYFINDER walk cm=4300.0")
            if i == 3:
                parts.extend(report([12]*512, k) for k in ("before_menu", "stop"))
            if i == 4:
                parts.append('[  1]LogCore: Display: Tracing Screenshot "Walk" taken with size: 1536 x 864')
        text = "\n".join(parts+["WAYFINDER PASS timed walk", "LogExit: Exiting.", CLOSE])
        result = tail.parse(text)
        self.assertEqual(tail.walk(text, result)["step_span_s"], 10)
        for a,b in (("4300.0", "490.0"), ("11:000", "10:000"), ("-WalkTiming", "-VerifyFPS"),
                    ("-game", "-game -VerifyFPS"), ("step=1", "step=2"), ("step=1", "LogScreenshot: step=1"),
                    ("guides=336", "guides=0"), ("Walk\"", "Live\"")):
            with self.subTest(marker=a), self.assertRaises(ValueError):
                tail.walk(text.replace(a, b, 1), result)

    def test_screenshot_review_offsets_are_modular(self):
        parts = ["LogInit: Command Line: -game -RenderOffscreen -unattended -WayfinderReview "
                 "-WayfinderMeter -VerifyFPS -WaymarkTest -SaveToUserDir -ResX=1536 -ResY=864"]
        for i in range(21):
            closed = 7 <= i <= 11 or i >= 19
            frame = (955+10*i) % 1000
            page = -1 if closed else 27
            parts.append(f"[{frame:3}]LogTemp: Display: WAYFINDER step={i} page={page} focus={page} "
                         f"keyboard={int(not closed)} cursor={int(not closed)} pause={int(12<=i<=18)}")
            if i == 5:
                parts.append("WAYFINDER live 100 Hz")
            if i == 12:
                frames = [10]*120
                frames[9], frames[59] = 80, 200
                parts.extend(report(frames, k, True, shots={60}) for k in ("before_menu", "stop"))
            if i == 19:
                parts.append("WAYFINDER counter without capture 90 FPS")
            if i in tail.STILLS:
                label = tail.STILLS[i]+("00010" if i == 10 else "")
                parts.append(f'[{frame:3}]LogCore: Display: Tracing Screenshot "{label}" taken with size: 1536 x 864')
        text = "\n".join(parts+["WAYFINDER PASS performance controls", "LogExit: Exiting.", CLOSE])
        result = tail.parse(text)
        self.assertFalse(tail.meter(text, result)["exact_identity"])
        self.assertEqual(result["stop"]["slowest"][1]["shot_offset_candidates"], ["Live"])
        for a, b in (("Quiet", "Live"), ("step=1 ", "step=5 "), ("90 FPS", "0 FPS"),
                     ("1536 x 864", "1536 x 800"), ("-VerifyFPS", "-VerifyBoots"), ("LogExit:", "Exit:")):
            with self.subTest(a=a), self.assertRaises(ValueError):
                tail.meter(text.replace(a, b, 1), result)

    def test_one_stall_or_six(self):
        fast = (512000/86-6000/13)/506
        for stalls in (1, 6):
            slow = (6000/13-(6-stalls)*fast)/stalls
            values = [slow]*stalls + [fast]*(512-stalls)
            log = report(values, "before_menu")+report(values+[125], menu={513})+CLOSE
            out = tail.parse(log)
            before = out["before_menu"]
            self.assertEqual((before["mean_engine_hz"], before["low_engine_hz"]), (86, 13))
            self.assertEqual(before["p99_ms"] > 50, stalls == 6)
            self.assertEqual(before["worst_share_of_tail"] > .8, stalls == 1)
            self.assertTrue(out["stop"]["slowest"][0]["menu"])
            self.assertEqual(out["comparison"]["only_in_stop_tail"], [513])
            self.assertIsNone(out["presented_hz"])

    def test_boundary_and_sticky_photo(self):
        for n in (1, 2, 99, 100, 101, 200, 499, 500, 501, 512, 600):
            values = [10.123456+2*(k%17) for k in range(n)]
            check = tail.parse(report(values, photo=True)+CLOSE)
            stop = check["stop"]
            self.assertTrue(check["photograph_in_session"])
            self.assertIsNone(check["before_menu"])
            self.assertEqual(stop["retained"], min(n, 512))
            if n in (100, 200, 500):
                self.assertIsNone(stop["p99_ms"])
            else:
                self.assertAlmostEqual(stop["p99_ms"], sorted(values[-512:], reverse=True)[min(512,n)//100], 4)

    def test_inconsistent_values_and_ids(self):
        log = report([20, 16]+[10]*102)+CLOSE
        for a, b in (("tail=2", "tail=1"), ("id=1 ", "id=2 "), ("id=2 ", "id=105 "),
                     ("low_fps=55.556", "low_fps=55.559"), ("20.0000", "17.1000"),
                     ("16.0000", "21.0000"), ("ms=20.0000", "ms=nan"), ("phase=stop", "phase=unknown"),
                     ("20.0000 menu=0 photo=0", "20.0000 menu=0 photo=1"), ("mean_fps=98.485", "mean_fps=58.997")):
            self.assertIn(a, log)
            with self.subTest(a=a), self.assertRaises(ValueError):
                tail.parse(log.replace(a, b, 1))

    def test_missing_duplicated_out_of_order_or_damaged(self):
        before = report([20]*501, "before_menu")
        stop = report([20]*508)
        for bad in (CLOSE, stop, before+CLOSE, stop+stop+CLOSE, stop+before+CLOSE, stop+CLOSE*2,
                    before+stop.replace("menu=0", "menu=1", 1)+CLOSE, before+report([20]*500)+CLOSE,
                    report([20], "before_menu", True)+stop+CLOSE, stop+"WAYFINDER FAIL\n"+CLOSE,
                    stop+"GENESIS_SLOW_FRAME incomplete\n"+CLOSE, CLOSE+stop):
            with self.assertRaises(ValueError):
                tail.parse(bad)

    def test_wrapped_window_unknown_evictions(self):
        before = report([20]*512, "before_menu", first=3000)
        stop = report([11]*512, first=5000)
        out = tail.parse(before+stop+CLOSE)
        self.assertEqual(out["comparison"]["common_tail_ids"], [])
        with self.assertRaises(ValueError):
            tail.parse(before+report([20]*512)+CLOSE)

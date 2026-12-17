"""Prove selector, restore and scope checks without running the console command."""
import unittest

from . import Pulse as p


def capture():
    header = ["EVENTS", *p.SIGNALS]
    rows = [["", "20", "13", "0" if 26 <= i < 62 else ".8", ".5", "0"] for i in range(82)]
    text = "Capture started. CSV ID: private\n"
    for state, i, age in ((0, 24, ".6061"), (1, 60, "1.5194")):
        stamp = f"[2026.12.17-11.43.34:000][{i+10:3d}]"
        command = f"Cmd: {p.CVAR} {state}"
        text += (stamp+f'LogCsvProfiler: Display: CSVEvent "{command}" [Frame {i}]\n'
                 +stamp+f'{p.CVAR} = "{state}"\n'
                 +stamp+f'LogPython: GENESIS_SHADOW_PULSE age={float(age):.4f} enabled={state}\n')
        rows[i][0] = f"{command}##{i*.025:.6f}"
    return text+'CSVEvent "Cmd: Input.-key W" [Frame 82]', header, rows


class TestPulse(unittest.TestCase):
    def test_separate_shadow_zero_from_inactive_world(self):
        text, h, rows = capture()
        h += ["Ticks/VolumetricCloud", "Ticks/Total"]
        for r in rows:
            r += ["2", "74"]
        rows[35][-2], rows[36][-2] = "", "0"
        result = p.analyze(text, h, rows, 82, True)["observed"]
        activity = result["ticks"]["Ticks/VolumetricCloud"]
        self.assertEqual((activity["missing"], activity["zero"], activity["both_clouds"]), (1, 1, 34))
        self.assertEqual(result["resumed_shadow_ms"], .8)
        for value in ("NaN", "0.8", "-1"):
            rows[35][-2] = value
            with self.assertRaises(ValueError):
                p.analyze(text, h, rows, 82, True)

    def test_response_is_measured(self):
        text, h, rows = capture()
        result = p.analyze(text, h, rows, 82, True)
        self.assertEqual(result["requested_off"]["counters"][p.SHADOW]["zero"], 34)
        signal = result["observed"]
        self.assertEqual((signal["off_lag_rows"], signal["on_lag_rows"]), (2, 2))
        self.assertEqual(signal["cloud_volume_positive_rows"], 36)
        rows[26][3] = ".3"
        self.assertEqual(p.analyze(text, h, rows, 82, True)["observed"]["off_lag_rows"], 3)
        for v in ("", ".1"):
            rows[35][3] = v
            self.assertIsNone(p.analyze(text, h, rows, 82, True)["observed"])

    def test_commands_readbacks_and_restoration(self):
        text, h, rows = capture()
        for bad in (text.replace("Frame 24", "Frame 25"), text.replace('= "1"', '= "0"'),
                    text.replace("enabled=1", "enabled=0"), text.replace("age=1.5194", "age=0.5000"),
                    text.replace("[ 70]", "[ 71]", 1), text.replace("enabled=0", "enabled=1"),
                    text.replace("Cmd: r.", "Cmd: other.", 1), text+"\n"+p.CVAR+" 0",
                    text.replace("GENESIS_SHADOW_PULSE", "REDACT", 1)):
            with self.assertRaises(ValueError):
                p.analyze(bad, h, rows, 82, True)
        with self.assertRaises(ValueError):
            p.analyze(text, h, rows, 60, True)
        rows[24][0], rows[25][0] = rows[25][0], rows[24][0]
        with self.assertRaises(ValueError):
            p.analyze(text, h, rows, 82, True)

    def test_unmarked_rows_and_flags(self):
        text, h, rows = capture()
        for log, data in ((text, []), ("", rows)):
            with self.assertRaises(ValueError):
                p.analyze(log, h, data, 82, False)
        p.control("-CloudShadowPulse", True)
        for command in ("-cloudshadowpulse", "-CloudShadowPulseX", "-CloudShadowPulse -CloudShadowPulse",
                        "-hidden=-CloudShadowPulse"):
            for enabled in (False, True):
                with self.assertRaises(ValueError):
                    p.control(command, enabled)

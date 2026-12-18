"""Synthetic 083 controls. No private logs or images required."""
import re
import unittest
from unittest.mock import patch

from . import WaterControls as W
from .TestColumnLog import fixture


def native():
    text = fixture()
    metadata = 'LogCsvProfiler: Display: Metadata set : commandline="""Game.uproject" '
    text = metadata+W.C.NATIVE.replace("PORT", "123")+'""\n'+text
    start = text.index("[0][  0]r.Water.")
    end = text.index("\n", text.index("Reflection =", start))
    settings = [
        "LogConfig: Set CVar [[r.Water.SingleLayer.ShadersSupportVSMFiltering:1]]",
        "[0][  0]LogConfig: Set CVar [[r.Water.SingleLayer.VSMFiltering:1]]",
    ]
    for key, source in zip(W.C.WATER, ("SystemSettingsIni", "Scalability", "Constructor"), strict=True):
        settings.extend([f"[0][  0]Cmd: r.Water.SingleLayer.{key}",
                         f'[0][  0]r.Water.SingleLayer.{key} = "1"      LastSetBy: {source}'])
    text = text[:start]+"\n".join(settings)+text[end:]
    return re.sub(r"ScreenShot(\d+)", lambda m: f"ScreenShot{5600+int(m[1]):05d}", text)


class WaterControls(unittest.TestCase):
    def test_receipts(self):
        text = native()
        # The ColumnLog fixture has artificial keys. The real reader must reject
        # them even when every shot and water observation is well formed.
        with self.assertRaisesRegex(ValueError, "inconsistent key arrivals"):
            W.parse(text, "Native")
        with patch.object(W.ColumnReplay, "reconstruct") as replay:
            shots = W.parse(text, "Native")
            replay.assert_called_once()
            self.assertEqual([name for name, _ in shots], [f"ScreenShot0{i}" for i in range(5611, 5625)])
            self.assertEqual(shots[0][1]["action"], "rock")
            self.assertEqual(shots[-1][1]["t"], 63.53333)
            for old, new in (("05611", "05612"), ("05611", "5611"), ("05624", "05625"),
                             ("VSMFiltering:1", "VSMFiltering:0"), ("Scalability", "Console"),
                             ('Reflection = "1"', 'Reflection = "0"'), ("-fps=60", "-fps=30"),
                             ("[147]LogTemp: Display: GENESIS_MEADOW", "[153]LogTemp: Display: GENESIS_MEADOW"),
                             ("width=2048", "width=2047"), ("wet=0.000000", "wet=0.100000")):
                self.assertIn(old, text)
                with self.subTest(old=old), self.assertRaises(ValueError):
                    W.parse(text.replace(old, new, 1), "Native")
            for arm in (*W.ARMS[1:], "Other"):
                with self.assertRaises(ValueError):
                    W.parse(text, arm)
            with self.assertRaises(ValueError):
                W.parse(text+"\n[0][  3]r.Water.SingleLayer.Reflection = \"0\"", "Native")

    def test_complete_matched_set(self):
        paths = dict.fromkeys(W.ARMS)
        with self.assertRaises(ValueError):
            W.read_all({"Native": None})
        for fault in ("none", "duplicate", "drift"):
            def read(path, arm):
                name = "Native" if fault == "duplicate" and arm == "Sky" else arm
                return [(name+str(i), dict(t=i, action="rock", rx=1.+.00001*(fault == "drift" and arm == "Sky")))
                        for i in range(14)]

            with patch.object(W, "read", read):
                if fault == "none":
                    self.assertEqual(len(W.read_all(paths)), 5)
                else:
                    with self.assertRaises(ValueError):
                        W.read_all(paths)

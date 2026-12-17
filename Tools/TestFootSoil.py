"""Read-only checks for Windward soil contact. No editor import required."""
import math
from pathlib import Path
import re
import unittest

from FootSoil import MARKER, PINS, PREVIOUS, PRINTS, check_pins, contact, layer


class FootSoil(unittest.TestCase):
    def test_native_graphs(self):
        root = Path(__file__).resolve().parents[1] / "Content/UnwrittenLands/Environment"
        for name in PREVIOUS:
            with self.subTest(name=name):
                raw = (root / (name + ".uasset")).read_bytes()
                if raw.startswith(b"version https://git-lfs"):
                    self.skipTest("Need hydrated " + name)
                code, = (part.decode().replace("\r", "") for part in raw.split(b"\0")
                         if MARKER.encode() in part)
                stock = code.replace(layer(name), "")
                new = contact(stock, name)
                self.assertIn(code, (stock, new))
                self.assertEqual(contact(new.replace("\n", "\r\n"), name), new)
                self.assertEqual(new.replace(layer(name), ""), stock)
                self.assertEqual(new.count(layer(name) + MARKER), 1)
                self.assertLess(new.index("float absorption ="), new.index(layer(name)))
                self.assertEqual("soak*gravel" in layer(name), name == "M_StreamDeposits")
                self.assertNotIn("LOCAL_WET", new)
                for bad in (stock.strip(), new + " ", new.replace("SoilPrint0.rgb", "0."),
                            stock.replace(MARKER, "")):
                    with self.assertRaises(ValueError):
                        contact(bad, name)

    def test_wiring(self):
        expected = {"SoilPrintCount", "SoilArea"}
        for n in range(8):
            expected.update((f"SoilPrint{n}", f"SoilPrintDir{n}"))
        self.assertEqual(set(PINS), expected)
        self.assertEqual(set(re.findall(r"\bSoil\w+", PRINTS)), expected)
        check_pins(["PositionCm", "GroundWetness"], False)
        check_pins(PINS, True)
        for names, installed in ((PINS[:-1], True), (PINS + ("soilarea",), True),
                                 (["SOILPRINTDIR3"], False)):
            with self.assertRaises(ValueError):
                check_pins(names, installed)

    def test_cost_and_fade(self):
        self.assertLess(PRINTS.index("dot(printDelta,printDelta)"), PRINTS.index("solePoints[8]"))
        self.assertLess(PRINTS.index("dot(delta,delta)<400."), PRINTS.index("length(h)"))
        self.assertIn("min(8,(int)SoilPrintCount)", PRINTS)
        self.assertIn("press=saturate(stamp.z)", PRINTS)
        self.assertIn("press>deepest", PRINTS)
        self.assertIn("1.-smoothstep(1.55,4.4,pixelCm)", PRINTS)
        self.assertNotRegex(PRINTS, r"\b(ddx|ddy|fwidth|sin|cos|Texture2DSample)\(")

    def test_sole_profile_and_bounds(self):
        # Rounded pads under the heel and forefoot. Include the feather
        # and the maximum grain offset when checking the 20 cm early out.
        self.assertIn("SoilArea.z+20.", PRINTS)
        pads = []
        for key, block in (("heel", "h"), ("toe", "f")):
            centre = float(re.search(key + r"=localSole-float2\(([-.\d]+),", PRINTS)[1])
            size = re.search(block + r"=max\(abs\(" + key + r"\)-float2\(([.\d]+),([.\d]+)\)", PRINTS)
            x, y = map(float, size.groups())
            r = float(re.search(key[0] + r"Edge=length\(" + block + r"\)-([.\d]+)", PRINTS)[1])
            self.assertLess(math.hypot(abs(centre) + x, y) + r + .32 + .58*4.4 + .50, 20)
            pads.append((centre - x - r, centre + x + r))
        self.assertEqual(pads, [(-14., -5.), (-2., 14.)])


if __name__ == "__main__":
    unittest.main()

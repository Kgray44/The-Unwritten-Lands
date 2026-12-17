"""Read-only checks for the stock and upgraded native marram motion."""
from pathlib import Path
import re
import unittest

from FootGrass import CONTACT, MARKER, MATERIAL, SCALARS, VECTORS, check_pins, contact


class FootGrass(unittest.TestCase):
    def test_contract(self):
        expected = {"GrassArea", "GrassLegCount", "GrassPrintCount"}
        for stem in ("GrassLeg", "GrassPrint"):
            for n in range(8):
                expected.update((stem + str(n), stem + "Dir" + str(n)))
        self.assertEqual(set(SCALARS + VECTORS), expected)
        self.assertEqual(set(re.findall(r"\bGrass\w+", CONTACT)), expected)
        self.assertEqual(CONTACT.count("[loop]"), 2)
        for name in ("GrassLegCount", "GrassPrintCount"):
            self.assertIn("min(8,(int)" + name + ")", CONTACT)
        for name in VECTORS[1:]:
            self.assertEqual(CONTACT.count(name + ".rgb"), 1)

    def test_pin_guards(self):
        pins = SCALARS + VECTORS
        check_pins(["LocalCm", "BendCm"], False)
        check_pins(pins, True)
        for names, installed in ((pins[:-1], True), (pins + ("grassleg0",), True),
                                 (["GRASSPRINTDIR6"], False)):
            with self.assertRaises(ValueError):
                check_pins(names, installed)

    def test_bound_and_release(self):
        # Broad phase must cover both point kernels. Never amplify
        # pressures by the number of players or move zero-weight bases.
        self.assertIn("GrassArea.z<=0.", CONTACT)
        self.assertIn("GrassArea.z+40.", CONTACT)
        self.assertIn("d2<1600.", CONTACT)
        self.assertIn("dot(d,d)<625.", CONTACT)
        self.assertIn("weight>0.", CONTACT)
        self.assertIn("weight/max(1.,pressure)", CONTACT)
        self.assertIn("saturate(stamp.z)", CONTACT)
        self.assertIn("saturate(legPoint.z)", CONTACT)
        self.assertNotIn("ClockSeconds", CONTACT)
        self.assertNotRegex(re.sub(r"//[^\n]*", "", CONTACT), r"\breturn\b")

    def test_windward_wpo(self):
        path = Path(__file__).resolve().parents[1] / "Content/UnwrittenLands/Environment"
        raw = (path / (MATERIAL + ".uasset")).read_bytes()
        if raw.startswith(b"version https://git-lfs"):
            self.skipTest("Need hydrated Windward grass")
        start = raw.index(b"float speed = length(WindVelocity.xy);")
        code = raw[start:raw.index(b"\0", start)].decode().replace("\r", "")
        stock = code.replace(CONTACT, "")
        upgraded = contact(stock)
        self.assertIn(code, (stock, upgraded))
        self.assertEqual(upgraded.replace(CONTACT, ""), stock)
        self.assertEqual(upgraded.count(CONTACT + MARKER), 1)
        self.assertEqual(contact(upgraded.replace("\n", "\r\n")), upgraded)
        self.assertLess(upgraded.index("float3 bend ="), upgraded.index(CONTACT))
        self.assertLess(upgraded.index(MARKER), upgraded.index("float rimCap"))
        for changed in (stock + " ", stock.replace(MARKER, ""),
                        upgraded.replace("GrassLeg1.rgb", "GrassLeg0.rgb"),
                        upgraded.replace("30.*rimSpan", "60.*rimSpan")):
            with self.assertRaises(ValueError):
                contact(changed)


if __name__ == "__main__":
    unittest.main()

"""Run without Unreal, an LFS checkout, GPU, SDK or third-party packages."""
import math
import struct
import unittest

from . import Rings, Trial


def f(value):
    return struct.unpack("f", struct.pack("f", value))[0]


def around(value):
    word, = struct.unpack("I", struct.pack("f", value))
    for delta in (-1, 0, 1):
        yield struct.unpack("f", struct.pack("I", max(0, word+delta)))[0]


class RingsTest(unittest.TestCase):
    def test_isolated_scope(self):
        src, _ = Rings.stock()
        self.assertEqual(src, Rings.variant(src, "control"))
        first, last = "        float radius = sqrt(dot(local,local)", "        axis = .8*axis+.6*tangent;"
        before, body, after = src[:src.index(first)], src[src.index(first):src.index(last)], src[src.index(last):]
        self.assertIn("float2 local = frac(uv)-centre-travel*(carry*age);", before)
        self.assertIn("Parameters.CameraVector.xy", before)
        self.assertIn("float3 rings[4]", after)
        for arm, limit in (("fixed", ".34"), ("age", ".094+.242*age")):
            code = Rings.variant(src, arm)
            expected = (before+"        float ringD2 = dot(local,local);\n"
                        f"        float ringLimit = {limit};\n"
                        "        [branch] if (life>0. && ringD2<ringLimit*ringLimit)\n        {\n")
            self.assertTrue(code.startswith(expected))
            self.assertTrue(code.endswith("        }\n"+after))
            inner = code[len(expected):-len("        }\n"+after)]
            self.assertEqual(body, "".join(row[4:] for row in inner.splitlines(True))
                             .replace("ringD2", "dot(local,local)"))
            for derivative in ("ddx(", "ddy(", "fwidth("):
                self.assertNotIn(derivative, inner)
        for src, arm in ((src+" ", "age"), (src, "unknown")):
            with self.assertRaises(ValueError):
                Rings.variant(src, arm)

    def test_support_at_adjacent_float_values(self):
        # Monotone radius. Test even one ULP inside each gate. Age is
        # saturated. Max width, echo speed and crater extent dominate.
        for a in [i/512 for i in range(513)]+[.064, .12, .24, .32, .39, .97]:
            for age in around(a):
                if age > 1:
                    continue
                for limit in (f(.34), f(f(.094)+f(f(.242)*age))):
                    for rr in around(f(limit*limit)):
                        radius = f(math.sqrt(f(rr+f(.000009))))
                        self.assertGreater(f(f(radius-f(.036))-f(f(.242)*age)), f(.057))
                        self.assertGreater(f(f(radius-f(.002))-f(f(.17)*age)), f(.057))
                        self.assertGreater(radius, f(.071))
        # Omitting the crater in a tight narrow-band variant would be unsafe.
        radius = math.sqrt(.067**2+.000009)
        self.assertGreater(radius, .036+.242*.02+.022)
        self.assertLess(radius, .071)

    def test_core_patch(self):
        text = (Rings.ROOT/Trial.REVIEW).read_text(encoding="utf8")
        updated = Trial.patch(text)
        compile(updated, Trial.REVIEW, "exec")
        self.assertEqual(Trial.review().count("@@ -"), 2)
        self.assertIn("assert len(water_selected)+len(saved_water)<=1", updated)
        for arm in ("fixed", "age"):
            self.assertEqual(updated.count(Trial.NAMES[arm]), 2)
            self.assertEqual(updated.count(Trial.FLAGS[arm]), 1)
            self.assertIn('"-FacetSaved","M_CreekFacets"', updated)
            suggestion = Trial.authoring(arm)
            compile(suggestion, "Core proposal", "exec")
            self.assertIn("verify_binary(ROOT/ASSET)", suggestion)
            self.assertIn("assets.does_asset_exist", suggestion)
            self.assertIn("check(trial, source, original).set_editor_property", suggestion)
        with self.assertRaises(ValueError):
            Trial.patch(updated)
        with self.assertRaises(ValueError):
            Trial.authoring("control")

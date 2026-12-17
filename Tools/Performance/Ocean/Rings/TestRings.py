"""Run without Unreal, an LFS checkout, GPU, SDK or third-party packages."""
import math
from importlib.util import find_spec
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
    @unittest.skipUnless(find_spec("numpy"), "optional NumPy 2 sampler")
    def test_group_model(self):
        from . import Groups
        if int(Groups.np.__version__.split(".")[0]) < 2:
            self.skipTest("NumPy 2 scalar promotion required")
        near, far = [Groups.measure((8, 4, 1.), v) for v in (.002, .10)]
        for stats in (near, far):
            self.assertGreater(stats["age"]["empty"], stats["fixed"]["empty"])
            for arm in stats.values():
                self.assertEqual(arm["groups"], 64*24*3)
                self.assertEqual(arm["empty"]+arm["mixed"]+arm["full"], arm["groups"])
                self.assertGreater(arm["needed"], 0)
                self.assertLessEqual(arm["skipped"]+arm["needed"], arm["lanes"])
        self.assertGreater(near["age"]["empty"], far["age"]["empty"])
        with self.assertRaisesRegex(ValueError, "Lost a live contribution"):
            Groups.measure((8, 4, 1.), .002, negative=True)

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

    def test_lighting_and_rain_commute(self):
        with self.assertRaises(ValueError):
            Rings.stock(blend=True)
        with self.assertRaises(ValueError):
            Trial.authoring("age", blend=True)
        text = (Rings.ROOT/Trial.REVIEW).read_text(encoding="utf8")
        if "-OutletBlendReview" in text:
            self.assertTrue(Trial.uses_outlet(text))
            self.assertIn("GENESIS_TIDAL_BLEND", Trial.patch(text))
            if "-OutletLaceReview" in text:
                self.assertIn("GENESIS_TIDAL_LACE", Trial.patch(text))
                self.assertIn("assert not (blend_review and lace_review)", Trial.patch(text))
            if "-OutletSprayReview" in text:
                self.assertIn("GENESIS_SPRAY_VIEW", Trial.patch(text))
                self.assertIn("assert outlet_faces and not (blend_review or lace_review)", Trial.patch(text))
                self.assertIn("assert spray_frame==24", Trial.patch(text))
            if "-HardFoamJoin" in text:
                self.assertIn("GENESIS_FOAM_STRENGTH", Trial.patch(text))
                self.assertIn('assert spray_review and "-HideOutletSpray" not in args', Trial.patch(text))
                self.assertEqual(Trial.patch(text).count("OutletFoamJoin"), text.count("OutletFoamJoin"))
            runoff = "GENESIS_WET_FLUX" in text
            src, rise = Rings.stock(outlet=True, blend=True, runoff=runoff)
            original, base_rise = Rings.stock()
            if runoff:
                self.assertIn("float2 area = AreaUV.xy;", src)
                self.assertIn("float spread=", rise)
                self.assertIn("GENESIS_WET_FLUX", Trial.patch(text))
                with self.assertRaises(ValueError):
                    Rings.stock(outlet=True, blend=True)
                with self.assertRaises(ValueError):
                    Trial.authoring("age", outlet=True, runoff=True)
            from RiverMouth import surface
            original_rise = surface(base_rise, True)
            from RiverMouth import creek_light
            self.assertEqual(rise, original_rise)
            self.assertNotEqual(src, original)
            for arm in Rings.ARMS:
                self.assertEqual(Rings.variant(src, arm), creek_light(Rings.variant(original, arm)))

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
        restored = updated.replace(',\n              "-RingFixedTrial":"M_CreekRingFixed",\n'
                                   '              "-RingAgeTrial":"M_CreekRingAge"', "")
        self.assertEqual(restored.replace(',"M_CreekRingFixed","M_CreekRingAge"', ""), text)
        if Trial.uses_outlet(text):
            self.assertIn('"-OutletSaved","M_RiverOutlet"', updated)
            if "-CompareJet" in text:
                self.assertIn('assert all(flag in args for flag in ("-OutletReview","-OutletSaved","-CoastShots"))', updated)
                self.assertIn('tide.set_vector_parameter_value("RiverJet",jet)', updated)
                self.assertIn("GENESIS_WAKE pocket_margin=", updated)
                self.assertIn("GENESIS_JET_PAIR phase=", updated)
            if "-OutletCost" in text:
                self.assertIn("assert outlet_cost!=outlet_faces and not compare_jet", updated)
                self.assertIn('assert ("-CoastShots" in args)==outlet_faces', updated)
                self.assertIn('("-OutletReview","-OutletSaved","-FaceControls")', updated)
                self.assertIn("GENESIS_TIDAL_COST PASS", updated)
            for marker in ("-FluxAudit", "-DrainageViews", "GENESIS_RILL DEFER player before setup"):
                self.assertIn(marker, updated)
            self.assertIn('"M_RiverOutlet","M_CreekRingFixed","M_CreekRingAge"):', updated)
        for arm in ("fixed", "age"):
            self.assertEqual(updated.count(Trial.NAMES[arm]), 2)
            self.assertEqual(updated.count(Trial.FLAGS[arm]), 1)
            self.assertIn('"-FacetSaved","M_CreekFacets"', updated)
            suggestion = Trial.authoring(arm)
            compile(suggestion, "Core proposal", "exec")
            self.assertIn("verify_binary(ROOT/ASSET, outlet=False, blend=False, runoff=False)", suggestion)
            self.assertIn("assets.does_asset_exist", suggestion)
            self.assertIn("check(trial, source, original).set_editor_property", suggestion)
        with self.assertRaises(ValueError):
            Trial.patch(updated)
        with self.assertRaises(ValueError):
            Trial.authoring("control")

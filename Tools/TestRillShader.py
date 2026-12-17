"""CPU source contracts for the creek. No Unreal import or shader compiler."""
import ast
from pathlib import Path
import unittest

import RillMaterial as material


def footfalls():
    source = Path(__file__).with_name("Wash.py").read_text(encoding="utf-8")
    return next(ast.literal_eval(node.value) for node in ast.parse(source).body
                if isinstance(node, ast.Assign) and node.targets[0].id == "RINGS")


class RillShader(unittest.TestCase):
    def setUp(self):
        self.rings = footfalls()
        self.shader = material.surface_code(self.rings)

    def test_channel_contract(self):
        self.assertIn("(VertexData.rg-.5)*4.", self.shader)
        self.assertIn("p - (flow*Drift", self.shader)
        self.assertIn("saturate(Turbulence)", self.shader)
        self.assertNotIn("VertexData.a", self.shader)
        self.assertEqual(material.RISE, "return float3(0.,0.,3.*Runoff*VertexData.b);")
        self.assertEqual(self.shader.count(self.rings), 1)
        self.assertLess(self.shader.index(self.rings), self.shader.index("SurfaceNormal ="))

    def test_strikes_expire_before_reseeding_or_crossing_cells(self):
        for token in ("layer<3u", ".332+.336*", "smoothstep(.39,.97,age)",
                      "float2(.036,.002)-age*float2(.242,.158)", ".022,.057)",
                      "asuint((int)floor(tick))", "axis = .8*axis+.6*tangent"):
            self.assertIn(token, self.shader)
        # Worst-case reach across all ages, cells, offsets and view angles.
        margin = min(.332, 1.-.332-.336)
        for origin, velocity in ((.036,.242),(.002,.158)):
            self.assertLess(origin + .97*velocity + .057, margin)
        self.assertLess(.071, margin)

    def test_dry_skip_and_visible_response(self):
        for token in ("float rain = saturate(RainIntensity)", "float sparkle = 0.",
                      "float drops = sqrt(rain)*", "[branch] if (drops>.001)",
                      "slope += radial*", "sparkle += weight*", "-.093*sparkle",
                      "+.31*sparkle", "foam+.56*sparkle"):
            self.assertIn(token, self.shader)

    def test_preserve_edits_and_repeat(self):
        for shader, rise in ((self.shader+"// authored", material.RISE),
                             (self.shader, "return 0;")):
            with self.assertRaises(RuntimeError):
                material.needs_update(shader, self.shader, rise)
        self.assertFalse(material.needs_update(self.shader.replace("\n", "\r\n"),
                                               self.shader, material.RISE))


if __name__ == "__main__":
    unittest.main()

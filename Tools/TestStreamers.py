import unittest

from DriftingWake import candidate, WAKE
from Estuary import shade
from RillMaterial import surface_code
from Streamers import streamers
from TestRillShader import footfalls


class Streamers(unittest.TestCase):
    def test_strands_keep_current_wake_rain_and_far_view(self):
        rings = footfalls()
        old = candidate(shade(surface_code(rings)), rings)
        new = streamers(old, rings)
        self.assertEqual(old.split("float rain =")[1], new.split("float rain =")[1])
        self.assertIn(WAKE, new)
        self.assertIn("lerp(flecks,ribbons,ribbonDetail)", new)
        self.assertIn("1.-smoothstep(.008,.028,footprint)", new)
        self.assertEqual(old.split("float lineMask")[0],
                         new.replace("float ribbons = 0.;\n", "").split("float lineMask")[0])
        self.assertIn("ribbons += w*crestPatch", new)
        for op in ("sin(", "cos(", "for (", "Texture", "ddx(", "ddy("):
            self.assertEqual(new.count(op), old.count(op))
        self.assertEqual(new, streamers(old.replace("\n", "\r\n"), rings))
        for edited in (old + "// artist edit", new, shade(surface_code(rings))):
            with self.assertRaises(ValueError):
                streamers(edited, rings)

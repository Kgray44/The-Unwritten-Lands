import itertools
import math
import unittest

from . import Trial as t


class DropFloor(unittest.TestCase):
    def test_edit_sites_only(self):
        source = t.sources(t.ROOT)[t.RAIN]
        begin = source.index("    for (auto& Drop : Rain)")
        end = source.index("        // A short shutter")
        floor = source[source.index(t.FLOOR):source.index("        if (!InCone) continue;")]
        for arm in t.ARMS:
            changed = t.transform(source, arm)
            self.assertTrue(changed.startswith(source[:begin]))
            self.assertTrue(changed.endswith(source[end:]))
            self.assertEqual(changed.count(floor), 1)
            self.assertEqual(changed.count("const float ViewFade="), 1)
            self.assertEqual(changed.count("FarAlpha<.004f"), int(arm in ("fade", "both")))
            self.assertEqual(changed.count(t.BELOW), int(arm in ("below", "both")))
            self.assertEqual(changed.count("Rand(0,1)<Density"), 1)
            if arm != "control":
                with self.assertRaises(ValueError):
                    t.transform(changed, "both")
                self.assertEqual(t.proposal(t.ROOT, arm).count("+++ b/"), 1)
        with self.assertRaises(ValueError):
            t.transform(source, "unknown")

    def test_independent_observer(self):
        source = t.sources(t.ROOT)[t.RAIN]
        for code, arm in enumerate(t.ARMS, 1):
            clean = t.transform(source, arm)
            self.assertNotIn("GenesisRainTrial", clean)
            observed = t.count_roles(clean, arm)
            self.assertEqual(observed.count("++RainQueries;\n"+t.FLOOR), 1)
            self.assertIn(f"GenesisRainTrial,{code},ECsvCustomStatOp::Set", observed)
            for role in ("Solo", "Host", "Peer"):
                self.assertEqual(observed.count("GenesisRain"+role), 5)
            with self.assertRaises(ValueError):
                t.count_roles(observed, arm)
        self.assertEqual(t.proposal(t.ROOT, "control"), "")

    def test_portable_harness_uses_same_loop(self):
        source = t.sources(t.ROOT)[t.RAIN]
        for arm in t.ARMS:
            changed = t.transform(source, arm)
            start = changed.index("    const double Base=")
            end = changed.index("    const double Submit=Audit")
            extracted = t.extract(changed)
            self.assertIn(changed[start:end], extracted)
            self.assertIn("RainVertices[Written]=Center+", extracted)
            self.assertIn("Rand(.035f,.12f)", extracted)
            self.assertEqual(extracted.count("{"), extracted.count("}"))

    def test_cutoffs_and_contact_rng(self):
        def adjacent(value):
            return [math.nextafter(value, x) for x in (-math.inf, value, math.inf)]

        for base, cone, radius, alpha, height, found in itertools.product(
                [-5120., 0., 2048.], [True, False], adjacent(820.**2), adjacent(.004),
                [-1., 0., 1e-15, 1., 80.], [True, False]):
            far = radius >= 820.**2
            if not cone and far:
                continue
            for prev in adjacent(base)+adjacent(base+height):
                for z in adjacent(base+height):
                    below = found and z <= base+height
                    draws_rng = below and height > 0 and not far and prev > base+height
                    emits = not below and cone and alpha >= .004
                    skip = (not cone and prev <= base) or (far and alpha < .004)
                    self.assertFalse(skip and (draws_rng or emits))

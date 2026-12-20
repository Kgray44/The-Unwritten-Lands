"""Verify batch motion inputs against the actual current tree masters, without UE."""
import hashlib
import math
from pathlib import Path
import runpy
import unittest


ROOT = Path(__file__).resolve().parents[3]
AUTHOR = runpy.run_path(str(ROOT / "Tools/Verdant/Arbor/AuthorProvince.py"))
import Bough


class Wind(unittest.TestCase):
    def test_current_masters(self):
        for kind, expected in AUTHOR["SOURCE"].items():
            with self.subTest(kind=kind):
                asset = ROOT / ("Content/UnwrittenLands/Verdant/Bough/M_Sunleaf"+kind+".uasset")
                data = asset.read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), expected)
                profile, = [r for r in Bough.PROFILE if r[1] == "M_Bough"+kind]
                original = Bough.motion(profile)
                self.assertIn(original.encode(), data)
                adapt = AUTHOR["adapt"]
                limit = Bough.Tissue.LIMIT
                code = adapt(kind, original, limit)
                self.assertNotIn("GetInstanceToWorldDF", code)
                self.assertIn("435.", code)
                self.assertEqual(code.count("LocalCm"), 1)
                self.assertIn("clamp(ScalePhase.x,.9,1.06)", code)
                self.assertIn("-34.,34.", code)
                self.assertIn("clamp(motion.z,-7.,7.)", code)
                for broken in (original + " ", original.replace("frameArbor", "other")):
                    with self.assertRaises(ValueError):
                        adapt(kind, broken, limit)

    def test_rotated_displacement(self):
        # Both clamps precede rotation and uniform scaling. Component extrema
        # occur at the box corners. The diagonal bounds every possible yaw.
        for section in ("SpruceSections", "MixedSections"):
            header = ROOT / ("Source/UnwrittenLands/Landscape/"+section+".h")
            self.assertIn("ExpandBy(FVector(53.,53.,9.))", header.read_text())
        self.assertLess(math.hypot(34,34)*1.06, 53.)
        self.assertLess(7.*1.06, 9.)


if __name__ == "__main__":
    unittest.main()

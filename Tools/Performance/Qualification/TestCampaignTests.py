"""Protect historical source boundaries without excluding new tests."""
from collections import Counter
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from . import CampaignTests as c


class Campaign(unittest.TestCase):
    def test_plan_is_complete_and_distinguishes_current_motion(self):
        historical = Counter(m for _, modules, _ in c.GROUPS for m in modules)
        self.assertEqual(len(historical), 31)
        self.assertEqual(historical["Experience.Drape.TestDrape"], 1)
        self.assertNotIn("Observatory.TestWork", historical)
        self.assertEqual(historical["Ocean.TestFoamWetness"], 1)
        self.assertNotIn("Perception.TestTurnSurvey", historical)
        self.assertEqual({m for m in historical if m.startswith("Perception.")},
                         {"Perception.TestKeys", "Perception.TestLimbTrial",
                          "Perception.TestMeadowReplay", "Perception.TestStages", "Perception.TestWarmBytes",
                          "Perception.TestPlants", "Perception.TestCutTrial", "Perception.TestPairRoute",
                          "Perception.TestTurnWork"})
        self.assertNotIn("Perception.TestSleeve", historical)
        self.assertEqual({m: n for m, n in historical.items() if n > 1}, {"Motion.DropFloor.TestDropFloor": 2})
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for module in (*historical, "Qualification.TestWetRain", "Future.TestNew"):
                path = (root/c.TOOLS/Path(*module.split("."))).with_suffix(".py")
                path.parent.mkdir(exist_ok=True, parents=True)
                path.touch()
            expected = ["Future.TestNew", "Qualification.TestWetRain"]
            self.assertEqual(c.plan(root), expected)
            (root/c.TOOLS/"Ground/TestStage.py").unlink()
            with self.assertRaises(ValueError):
                c.plan(root)

    def test_missing_or_unexpected_object_is_fatal(self):
        for entry in (b"", b"100644 blob id 262145\tSource/UnwrittenLands/X.h\n",
                      b"120000 blob id 9\tSource/UnwrittenLands/X.h\n",
                      b"100644 blob id 9\tSource/UnwrittenLands/Y.h\n"):
            with tempfile.TemporaryDirectory() as tmp, patch.object(c, "git", return_value=entry):
                with self.assertRaises(ValueError):
                    c.stage(Path(tmp), "revision", ("Example.Test",), ("X.h",))

    def test_history_cannot_fall_back_to_local_game_sources(self):
        entry = b"100644 blob id 5\tSource/UnwrittenLands/X.h\n"
        with tempfile.TemporaryDirectory() as tmp, patch.object(c, "git", side_effect=[entry, b"prior"]) as git:
            c.stage(Path(tmp), "revision", ("Example.Test",), ("X.h",))
            self.assertEqual((Path(tmp)/c.SRC/"X.h").read_bytes(), b"prior")
            git.assert_called_with("cat-file", "blob", "id")

    def test_pointer_rejection(self):
        entry = b"100644 blob id 29\tSource/UnwrittenLands/X.h\n"
        with tempfile.TemporaryDirectory() as tmp, patch.object(
                c, "git", side_effect=[entry, b"version https://git-lfs/x"]):
            with self.assertRaises(ValueError):
                c.stage(Path(tmp), "revision", ("Example.Test",), ("X.h",))

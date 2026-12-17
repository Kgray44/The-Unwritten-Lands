import contextlib
import io
import tempfile
import unittest
from pathlib import Path

from Tools.Performance.Meadow.Chance import Trial


class ChanceTest(unittest.TestCase):
    def test_keep_face_and_clearance_pair(self):
        src = Trial.meadow(Trial.ROOT)
        self.assertEqual(Trial.change(src).split(Trial.SIZE)[1], src.split(Trial.SIZE)[1])
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / Trial.SOURCE).mkdir(parents=True)
            (root / Trial.SOURCE / "Meadow.cpp").write_bytes(src.encode())
            (root / Trial.SOURCE / "StoneClearance.h").write_bytes(b"other yaw mapping")
            with self.assertRaises(ValueError):
                Trial.meadow(root)

    def test_control_and_trial(self):
        patch = Trial.patch(Trial.ROOT)
        self.assertIn("ChanceFlag && GetNetMode()==NM_Standalone", patch)
        self.assertIn("#if !UE_BUILD_SHIPPING", patch)
        self.assertEqual(1, patch.count("DensityRoll>=GrassCover*PatchChance*1.021"))
        self.assertEqual(1, Trial.CANDIDATE.count("Rand(2)"))
        self.assertEqual(Trial.CANDIDATE.split(Trial.HABITAT)[1],
                         Trial.DECIDE.replace("Rand(2)", "DensityRoll") + Trial.SIZE)
        self.assertEqual(Trial.ORIGINAL.count("Coast::HabitatAt"), 1)
        self.assertEqual(Trial.CANDIDATE.count("Coast::HabitatAt"), 1)

    def test_reject_drift(self):
        old = (Trial.ROOT / Trial.SOURCE / "Meadow.cpp").read_text(encoding="utf-8")
        for source in [old + Trial.ORIGINAL, old.replace(Trial.CHANCE, ""), old.replace(Trial.ANCHOR, "")]:
            with self.assertRaises(ValueError):
                Trial.change(source)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "Habitat.h"
            base = Trial.inputs(Trial.ROOT)["Habitat.h"]
            path.write_bytes(base.replace("\n", "\r\n").encode())
            self.assertEqual(Trial.checked(path, Trial.HEADERS[path.name]), base)
            path.write_bytes(base.replace(".36+", ".7+").encode())
            with self.assertRaises(ValueError):
                Trial.checked(path, Trial.HEADERS[path.name])

    def test_mixed_and_incomplete_pairs(self):
        pairs = "".join(f"pair {i} 1.5 {1 if i%2 else 3}\n" for i in range(12))
        data = ("case fixture\n" + pairs) * 5
        with contextlib.redirect_stdout(io.StringIO()) as output:
            Trial.summarize(data)
        self.assertEqual(5, output.getvalue().count("6/12 wins"))
        for trial in (data[:-8], data.replace("pair 1 ", "pair 0 "), data.replace("1.5", "nan"), data*2):
            with self.assertRaises(ValueError), contextlib.redirect_stdout(io.StringIO()):
                Trial.summarize(trial)

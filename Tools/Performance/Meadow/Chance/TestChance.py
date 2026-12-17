import contextlib
import hashlib
import io
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from Tools.Performance.Meadow.Chance import Trial


class ChanceTest(unittest.TestCase):
    def test_keep_face_and_clearance_pair(self):
        src = Trial.meadow(Trial.ROOT)
        self.assertEqual(Trial.change(src).split(Trial.SIZE)[1], src.split(Trial.SIZE)[1])
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / Trial.SOURCE).mkdir(parents=True)
            pins, _ = Trial.MEADOW[Trial.blob(src.encode())]
            for name in ("Meadow.cpp", *pins):
                (root / Trial.SOURCE / name).write_bytes((Trial.ROOT / Trial.SOURCE / name).read_bytes())
            self.assertEqual(Trial.meadow(root), src)
            (root / Trial.SOURCE / "StoneClearance.h").write_bytes(b"other yaw mapping")
            with self.assertRaises(ValueError):
                Trial.meadow(root)

    def test_versions_cannot_mix(self):
        # Exercise historical pair selection without requiring a full Git checkout.
        self.assertEqual({key[:7] for key in Trial.MEADOW}, {"c92d694", "93780f9", "46df23f"})
        for source, (pins, _) in Trial.MEADOW.items():
            names = {"Habitat.h", "CoastField.h", "CoastLandform.h", "StoneClearance.h"}
            if source.startswith("46df23f"):
                names.update({"CoastRill.h", "CoastRoots.h"})
            self.assertEqual(set(pins), names)
            files = {"Meadow.cpp": source, **pins}
            with patch.object(Trial, "bounded", side_effect=lambda path: (path.name, files[path.name])):
                self.assertEqual(Trial.meadow(Trial.ROOT), "Meadow.cpp")
                self.assertEqual(set(Trial.inputs(Trial.ROOT)), set(Trial.HEADERS))
                for name, expected in pins.items():
                    others = {p[name] for p, _ in Trial.MEADOW.values() if name in p} - {expected}
                    for changed in others | {"unreviewed"}:
                        with self.subTest(source=source, name=name, changed=changed), \
                                patch.dict(files, {name: changed}), self.assertRaises(ValueError):
                            Trial.reviewed(Trial.ROOT)

    def test_terrain_generations_are_indivisible(self):
        pins, _ = Trial.MEADOW[Trial.SEATED]
        for mask in range(8):
            files = {"Meadow.cpp": Trial.SEATED, **pins}
            for bit, (name, digest) in enumerate(Trial.SMOOTH_BED.items()):
                if mask & (1 << bit):
                    files[name] = digest
            with self.subTest(mask=mask), patch.object(
                    Trial, "bounded", side_effect=lambda p: (p.name, files[p.name])):
                if mask not in (0, 7):
                    with self.assertRaises(ValueError):
                        Trial.reviewed(Trial.ROOT)
                    continue
                self.assertEqual(Trial.reviewed(Trial.ROOT, smooth_bed=mask == 7)[0], "Meadow.cpp")
                with self.assertRaises(ValueError):
                    Trial.reviewed(Trial.ROOT, smooth_bed=mask != 7)

    def test_exact_generated_outputs(self):
        source = Trial.meadow(Trial.ROOT)
        digest = hashlib.sha256(Trial.patch(Trial.ROOT).encode()).hexdigest()
        reverted = Trial.change(source).replace(Trial.SELECT, "").replace(Trial.CANDIDATE, Trial.ORIGINAL)
        self.assertEqual(reverted, source)
        if "if (Marram) Seat(Plants.Last());" in source:
            self.assertEqual(digest, "d634685b86d24f93291785967468d764dd20567f202eab68c3abb6115b7c72da")
        else:
            self.assertEqual(digest, "99fb12848b0f658b61219be05894de4e9129d1101997f3cb0ba072c2785a8d37")
        with patch.object(Trial, "CANDIDATE", Trial.CANDIDATE.replace("1.021", ".70")):
            with self.assertRaisesRegex(ValueError, "output"):
                Trial.change(source)
        for code, expected in (
            (Trial.ORIGINAL, "91d66cf493157862d269b81a4af6e6f5b2e91b715e112503919267fe1c200dd0"),
            (Trial.CANDIDATE, "e245b5877c8beb0e254b58f7b9296fc3e9e3bc9bd0cd40cb7965c5fbb383f775"),
        ):
            self.assertEqual(hashlib.sha256(Trial.fragment(code).encode()).hexdigest(), expected)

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

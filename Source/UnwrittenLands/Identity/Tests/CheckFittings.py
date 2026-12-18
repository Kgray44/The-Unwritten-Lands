"""Validate exact local dependencies without opening Unreal or uploading a binding."""
from hashlib import sha256
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

SOURCE = Path(__file__).resolve().parents[1]
PROJECT = SOURCE.parents[2]
sys.path.insert(0, str(PROJECT / "Tools"))
import LocalOutfit

ROOT = PROJECT / "Content" / "UnwrittenLands" / "Characters"
ASSETS = {
    "SM_TrailPack": "f451b22a1612cb96837968842c4c28ad0ca256b34074a81cb34607f5e2683d58",
    "M_TrailCanvas": "3d74d0a12aa8001e5d36dc0f2bbf76b98c2916b40b8dd4b2e9c0a62ed68a0e9f",
    "M_SaltWool": "91d0fb8bbdc5ffb04b1442a045432db0a257d4de2e8236a0fd45cb21fdbe3605",
    "M_WandererBase": "ca8b94fd9df47225b71aeeef737278ec70b9d7b4e5da2e5b3416d00601b97bbe",
    "Portrait/M_ChestnutFace": "fd32786083b8af1f2e93deb814d56dd7f7cc19f65ea53553156c6674327061b8",
    "Portrait/M_SmileFace": "73ec36f852e20a4a551eff8b00335631c4de2fc425de8e3db83860cd7349f65e",
    "Portrait/SM_WrenFace": "111f5eaaaa9afb07e2e92885d7a2c5d168857c0d4d3e102102a4952e13361e84",
    "Portrait/T_WandererPortrait": "9de487765e408283d162f35c86e908191dc92ea16daba60c689d401e9f36bde7",
    "Tailor/M_HillCloth": "c8a4ca48c8aba10a75ff6c7368d74bc992d42153adc45f7bb1dff50465a18c3a",
    "Tailor/M_WeltLeather": "a9ffda065d640418730d4f7ddcff361831b3f06f3fc4de137b036db9bcd108e5",
}


def verify(path, digest):
    if path.resolve() != path or not path.is_file() or path.stat().st_size > 8 * 1024**2:
        raise ValueError(f"Missing or redirected {path.name}")
    if sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Preserve and review changed {path.name}")


class TestFittings(unittest.TestCase):
    def test_original_materials_and_portrait(self):
        for name, digest in ASSETS.items():
            with self.subTest(name=name):
                verify(ROOT / (name + ".uasset"), digest)

    def test_local_garments_untracked(self):
        for name, digest in LocalOutfit.BOUND.items():
            with self.subTest(name=name):
                file = LocalOutfit.TAILOR / name
                verify(PROJECT / file, digest)
                tracked = subprocess.check_output(["git", "ls-files", "--", file.as_posix()], cwd=PROJECT)
                self.assertFalse(tracked)

    def test_missing_and_changed(self):
        with tempfile.TemporaryDirectory() as tmp:
            file = Path(tmp).resolve() / "fixture"
            with self.assertRaises(ValueError):
                verify(file, "0" * 64)
            file.write_bytes(b"local edit")
            with self.assertRaises(ValueError):
                verify(file, "0" * 64)
            self.assertEqual(file.read_bytes(), b"local edit")


if __name__ == "__main__":
    unittest.main()

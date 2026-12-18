from hashlib import sha256
import subprocess
import unittest

from . import PairRoute as R


class PairRoute(unittest.TestCase):
    def test_all_printed_arms_have_the_same_route(self):
        root = R.ObserverPatch.ViewTrial.ROOT
        route = R.patch("route", root)
        expected = {
            "route": "982d06a209d90f189cff586ef8309509251f980e7b86e36d5bc06eea18d96bfb",
            "observer": "832095613a3121a7dab675d17def618e065ed10cc5bd6dc52165fc8af37a0caf",
            "keys": "1ca4122243db867108c6e2dae3f0bc5f81a7b9ec7b0cefa6915551254a9bdb85",
            "stages": "e79a75cf4355ae6762deb3419403edcb1e96582881f5defa420112f2a2b78c8f",
            "plants": "a03b6b3f0e49f57751598034462f1970a1311e055bee7313cd862c4f0bbc02fa",
        }
        for mode, digest in expected.items():
            with self.subTest(mode=mode):
                patch = R.patch(mode, root)
                self.assertTrue(patch.endswith(route))
                self.assertEqual(sha256(patch.encode()).hexdigest(), digest)
                subprocess.run(["git","apply","--check","--whitespace=error","-"], cwd=root,
                               input=patch.encode(), check=True, timeout=10)

    def test_only_version_seven_is_added(self):
        old = (R.ObserverPatch.ViewTrial.ROOT/R.SOURCE).read_text(encoding="utf8")
        new = R.companion(old)
        changed = [(a,b) for a,b in zip(old.splitlines(), new.splitlines(), strict=True) if a != b]
        self.assertEqual(len(changed), 3)
        for a, b in changed:
            self.assertIn('get_editor_property("version")', a)
            self.assertEqual(b.replace(",6,7):", ",6):"), a)
        for bad in (new, old+" ", old.replace("3,4", "3,5")):
            with self.assertRaises(ValueError):
                R.companion(bad)

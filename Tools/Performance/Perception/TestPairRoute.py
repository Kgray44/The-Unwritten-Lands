from hashlib import sha256
import subprocess
import unittest

from . import PairRoute as R


def original_observer(root):
    # Core stages the pre-readout observer for the historical proposal
    # suite. Select a full expected diff by that exact file, never by output.
    from Tools.Performance.Meadow.Chance.Trial import bounded
    observer = bounded(root/"Source/UnwrittenLands/Performance/Perception/MeadowObserver.h")[1]
    if observer == "89bd065429fe7c4ca55f65b48d0081d92b8e5e7b":
        return True
    if observer != "0174da45705d0e4d7192b8a1feb28829095290f9":
        raise ValueError("Review observer before checking trial diffs")
    return False


class PairRoute(unittest.TestCase):
    def test_all_printed_arms_have_the_same_route(self):
        root = R.ObserverPatch.ViewTrial.ROOT
        route = R.patch("route", root)
        expected = {
            "route": "982d06a209d90f189cff586ef8309509251f980e7b86e36d5bc06eea18d96bfb",
            "observer": "832095613a3121a7dab675d17def618e065ed10cc5bd6dc52165fc8af37a0caf",
            "keys": "2136e676ed3f35456b04674ae85cecc2ae808802386a67710e8d44be667f8dd3",
            "stages": "6f9e661d7b9f4ba0043ec190a277b835359fb080e3b685e3c3f73fdebe38639c",
            "plants": "7c7aa3e69e7f13e96175c96cb6439173e2c8fb739897bfdffc000ee4bffc764d",
        }
        if original_observer(root):
            expected.update(keys="1ca4122243db867108c6e2dae3f0bc5f81a7b9ec7b0cefa6915551254a9bdb85",
                            stages="e79a75cf4355ae6762deb3419403edcb1e96582881f5defa420112f2a2b78c8f",
                            plants="a03b6b3f0e49f57751598034462f1970a1311e055bee7313cd862c4f0bbc02fa")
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

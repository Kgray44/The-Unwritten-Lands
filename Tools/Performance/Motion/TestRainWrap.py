"""Validate the unapplied rain proposal without touching any shared file."""
from pathlib import Path
import unittest
from unittest.mock import patch

if __package__:
    from . import RainWrap as rain
else:
    import RainWrap as rain


class RainPatchChecks(unittest.TestCase):
    root = Path(__file__).resolve().parents[3]

    def test_guard_and_fallback(self):
        before = (self.root / rain.SOURCE).read_text(encoding="utf-8")
        candidate = before.replace(rain.ORIGINAL, rain.REPLACEMENT)
        probe = rain.generate(self.root, True)
        self.assertIn(rain.REPLACEMENT, probe)
        self.assertIn("defined(_M_FP_PRECISE)", rain.MODE)
        self.assertIn("!defined(__FAST_MATH__)", rain.MODE)
        self.assertIn("if (radius==1080. && offset>=0. && offset<span)", probe)
        self.assertEqual(probe.count(rain.ORIGINAL), 1)
        self.assertIn("#endif\n" + rain.ORIGINAL, probe)
        self.assertIn(probe[probe.index("inline double NearEye"):].removesuffix("}\n"), candidate)
        self.assertNotIn("Enabled", candidate)

    def test_only_insertions(self):
        diff = rain.generate(self.root).splitlines()
        self.assertEqual(diff[:2], ["--- a/" + rain.SOURCE, "+++ b/" + rain.SOURCE])
        self.assertFalse(any(line.startswith("-") for line in diff[2:]))
        self.assertEqual(sum(line.startswith("@@") for line in diff), 1)

    def test_drift_refused(self):
        old, caller = [(self.root / path).read_text(encoding="utf-8")
                       for path in (rain.SOURCE, rain.RUNTIME)]
        for pair in ((old + "// owner edit", caller),
                     (old.replace(rain.ORIGINAL, rain.REPLACEMENT), caller),
                     (old, caller.replace("Radius=1080.", "Radius=1160.")),
                     (old, caller.replace("Coast::NearEye(", "Wrap(", 1))):
            with patch.object(Path, "read_text", side_effect=pair), self.assertRaises(ValueError):
                rain.generate(self.root)


if __name__ == "__main__":
    unittest.main()

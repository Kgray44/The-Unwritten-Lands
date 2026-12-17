"""Dry-run checks for the projection generator. No application or UE launch."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from . import ReachPatch as p
from .Pairs import summarize


class Reach(unittest.TestCase):
    def test_pair_order_and_difference(self):
        raw = "Windward nodes=68465 wet=9733 projections=606100 reaches=151 terms_bytes=8456\n"
        raw += "".join(f"pair {i} 10.000000 {12 if i%2 else 6}.000000\n" for i in range(16))
        result = summarize(raw)
        self.assertEqual((result["saved_ms"], result["saved_pct"], result["faster"]), (1, 10, 8))
        self.assertEqual((result["stock_first_saved_ms"], result["prepared_first_saved_ms"]), (4, -2))
        for bad in (raw+"extra", raw.replace("pair 9", "pair 8"), raw.replace("10.000000", "nan"),
                    raw.replace("68465", "0"), raw.replace("10.000000", "0.000000"),
                    raw.replace("9733", "0"), raw.replace("606100", "0")):
            with self.assertRaises(ValueError):
                summarize(bad)

    def test_dry_application(self):
        patch = p.generate()
        self.assertEqual(patch.count("\n+++ b/"), 1)
        subprocess.run(["git", "apply", "--check", "-"], input=patch.encode(), cwd=p.ROOT, check=True)
        self.assertEqual(patch.count("Terms.reserve"), 1)
        self.assertIn("V=Original;", patch)
        self.assertIn("GENESIS_REACH FAIL", patch)
        self.assertLess(patch.index("FPlatformTime::Seconds()-Start"), patch.index("GENESIS_REACH count="))

    def test_pinned_inputs(self):
        for name in p.PINS:
            source = (p.ROOT/p.SOURCE/name).read_text(encoding="utf8")
            self.assertEqual(source, p.reviewed(name, source))
            with self.assertRaises(ValueError):
                p.reviewed(name, source+" ")
        for text in ("", "repeat repeat"):
            with self.assertRaises(ValueError):
                p.replace(text, "repeat", "new")

    def test_clean_core_includes_terms_and_protects_edits(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root/p.SOURCE).mkdir(parents=True)
            for name in p.PINS:
                (root/p.SOURCE/name).write_bytes((p.ROOT/p.SOURCE/name).read_bytes())
            patch = p.generate(root)
            self.assertEqual(patch.count("\n+++ b/"), 2)
            self.assertIn("--- /dev/null\n+++ b/"+p.TERMS.as_posix(), patch)
            subprocess.run(["git", "apply", "--check", "-"], input=patch.encode(), cwd=root, check=True)
            path = root/p.TERMS
            path.parent.mkdir(parents=True)
            path.write_text("updated", encoding="utf8")
            with self.assertRaises(ValueError):
                p.generate(root)

    def test_replay_keeps_reference(self):
        trial = p.generate(replay=True)
        self.assertTrue(trial.startswith('#include "CoastRill.h"'))
        self.assertEqual(trial.count("if (d>=nearest) continue;"), 1)
        self.assertEqual(trial.count("ChannelFlow("), 1)
        self.assertEqual(trial.count("Terms["), 7)
        self.assertIn("return Course.Vertex(", trial)
        self.assertIn("#else\n"+p.ORIGINAL+"\n#endif", p.CALL)
        self.assertIn("+#else\n "+p.ORIGINAL+"\n+#endif", p.generate())


if __name__ == "__main__":
    unittest.main()

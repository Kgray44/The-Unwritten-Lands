"""Dry-run checks for the projection generator. No application or UE launch."""
import subprocess
import unittest

from . import ReachPatch as p
from .Pairs import summarize


class Reach(unittest.TestCase):
    def test_pair_order_and_difference(self):
        raw = "Windward nodes=68465 wet=1 projections=70000 reaches=151 terms_bytes=8456\n"
        raw += "".join(f"pair {i} 10.000000 {12 if i%2 else 6}.000000\n" for i in range(16))
        result = summarize(raw)
        self.assertEqual((result["saved_ms"], result["saved_pct"], result["faster"]), (1, 10, 8))
        self.assertEqual((result["stock_first_saved_ms"], result["prepared_first_saved_ms"]), (4, -2))
        for bad in (raw+"extra", raw.replace("pair 9", "pair 8"), raw.replace("10.000000", "nan"),
                    raw.replace("68465", "0"), raw.replace("10.000000", "0.000000")):
            with self.assertRaises(ValueError):
                summarize(bad)

    def test_dry_application(self):
        patch = p.generate()
        self.assertEqual(patch.count("\n+++ b/"), 2)
        subprocess.run(["git", "apply", "--check", "-"], input=patch.encode(), cwd=p.ROOT, check=True)
        self.assertEqual(patch.count("ReachTerms.Reserve"), 1)
        self.assertIn("V=Original;", patch)
        self.assertIn("GENESIS_REACH FAIL", patch)

    def test_pinned_inputs(self):
        for name in p.PINS:
            source = (p.ROOT/p.SOURCE/name).read_text(encoding="utf8")
            self.assertNotEqual(source, p.change(name, source))
            with self.assertRaises(ValueError):
                p.change(name, source+" ")
        for text in ("", "repeat repeat"):
            with self.assertRaises(ValueError):
                p.replace(text, "repeat", "new")

    def test_replay_keeps_reference(self):
        source = (p.ROOT/p.SOURCE/"CoastRill.h").read_text(encoding="utf8")
        reference = source[source.index(p.POINT):source.index("\n};", source.index(p.POINT))]
        trial = p.generate(replay=True)
        self.assertIn(reference.replace(" Vertex(", " Reference("), trial)
        self.assertEqual(trial.count("if (d>=nearest) continue;"), 2)
        self.assertEqual(trial.count("ChannelFlow("), 2)
        self.assertEqual(trial.count("Prepared ? terms["), 6)
        self.assertEqual(trial.count("        return Sample<true>"), 1)


if __name__ == "__main__":
    unittest.main()

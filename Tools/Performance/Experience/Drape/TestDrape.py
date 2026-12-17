"""Headless preflight for the opt-in cloth experiment."""
import unittest
from . import Trial as trial


class ClothTrial(unittest.TestCase):
    def test_independent_arms(self):
        original = trial.sources(trial.ROOT)[trial.DRAPE]
        self.assertEqual(original, trial.transform(original, "Original"))
        for arm in trial.ARMS:
            out = trial.transform(original, arm)
            packed = arm in ("Packed", "Both", "Combined")
            prefix = arm in ("Prefix", "Both", "Combined")
            self.assertEqual("VertexIndex(a),VertexIndex(k)" in out, packed)
            self.assertEqual("N<=65536" in out, packed)
            self.assertEqual("Count-1-(i-Pinned)" in out, prefix)
            self.assertEqual("if (link.b<W) continue;" in out, not prefix)
            def constraints(source):
                return source[source.index("                Point& a=Position"):source.index("// Long-range")]
            self.assertEqual(constraints(out), constraints(original))
            self.assertEqual("RiseLimit[k-W]" in out, arm in ("Limits", "Combined"))
        both = trial.transform(original, "Combined")
        for arm in trial.ARMS[1:]:
            with self.assertRaises(ValueError):
                trial.transform(both, arm)

    def test_pinned_range_and_order(self):
        w = 21
        links = []
        for k in range(w*w):
            j, i = divmod(k, w)
            for active, distance in ((j, w), (i, 1), (j and i, w+1), (j and i<w-1, w-1),
                                     (j>1, 2*w), (i>1, 2)):
                if active:
                    links.append((k-distance, k))
        self.assertEqual(len(links), 2438)
        self.assertTrue(all(0 <= a < b < w*w <= 65536 for a, b in links))
        pinned = (w-1)+(w-2)
        self.assertEqual(pinned, 39)
        for reverse in (False, True):
            old = [link for link in (reversed(links) if reverse else links) if link[1]>=w]
            new = [links[len(links)-1-(i-pinned) if reverse else i] for i in range(pinned, len(links))]
            self.assertEqual(new, old)
            self.assertTrue(any(a<w for a, _ in new))

    def test_proposal_only_changes_cloth(self):
        for arm in trial.ARMS[1:]:
            diff = trial.proposal(trial.ROOT, arm)
            self.assertEqual([s for s in diff.splitlines() if s.startswith(("--- ", "+++ "))],
                             [prefix+trial.SRC+trial.DRAPE for prefix in ("--- a/", "+++ b/")])
        with self.assertRaises(ValueError):
            trial.proposal(trial.ROOT, "unknown")
        with self.assertRaises(ValueError):
            trial.once("aa", "a", "b")

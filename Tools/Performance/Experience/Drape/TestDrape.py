"""Headless preflight for the opt-in cloth experiment."""
import hashlib
import io
import unittest
from pathlib import Path
import tempfile
from unittest.mock import patch
from . import Trial as trial


class ClothTrial(unittest.TestCase):
    def test_variant_names_cannot_shadow_the_runtime(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(trial.subprocess, "run") as compiler:
            root = Path(tmp)
            trial.build(trial.ROOT, root, "precise")
            compiler.assert_called_once()
            source = trial.sources(trial.ROOT)
            has_tunic = trial.TUNIC in source
            has_boots = "void FitBoot(" in source[trial.DRAPE]
            self.assertEqual("/DUL_TRIAL_TUNIC=1" in compiler.call_args.args[0], has_tunic)
            self.assertEqual("/DUL_TRIAL_BOOTS=1" in compiler.call_args.args[0], has_boots)
            self.assertEqual(has_boots, hashlib.sha256(source[trial.DRAPE].encode()).hexdigest()
                             == trial.BOOT_SHA)
            self.assertFalse(has_boots and not has_tunic)
            self.assertEqual((root/trial.TUNIC).exists(), has_tunic)
            if has_tunic:
                self.assertIn("using ExplorerDrape::Tunic;", (root/"DrapeOriginal.h").read_text(encoding="utf-8"))
                self.assertEqual((root/trial.TUNIC).read_text(encoding="utf-8"), source[trial.TUNIC])
            replay = (trial.HERE/"Replay.cpp").read_text(encoding="utf-8")
            self.assertNotIn("limits.h", {p.name.lower() for p in root.iterdir()})
            for arm in trial.ARMS:
                header = "Drape"+arm+".h"
                self.assertIn('#include "'+header+'"', replay)
                self.assertTrue((root/header).is_file())
            self.assertIn('#include "DrapeOriginal.h"', (root/"DrapeLimits.h").read_text(encoding="utf-8"))

    def test_reviewed_inputs_reject_individual_drift(self):
        source = trial.sources(trial.ROOT)
        for changed in source:
            def read(path, mode):
                self.assertEqual(mode, "rb")
                name = path.relative_to(trial.ROOT/trial.SRC).as_posix()
                return io.BytesIO((source[name] + ("// changed" if name == changed else "")).encode())
            with self.subTest(changed=changed), patch.object(Path, "open", read):
                with self.assertRaisesRegex(ValueError, "Review changed input"):
                    trial.sources(trial.ROOT)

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
            if "void FitBoot(" in original:
                def project(source):
                    return source[source.index("    static void Project("):source.index("    void Advance(")]
                self.assertIn("if (f.Boots", project(out))
                self.assertEqual(project(out), project(original))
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

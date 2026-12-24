import json
from pathlib import Path
import tempfile
import unittest

from Retention import inventory, manifest, release


class Retention(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.slots = self.root / "Slots"
        self.evidence = self.root / "Evidence"
        self.evidence.mkdir()
        for n in range(7, 11):
            self.reserve(n)
        (self.root / "latest.json").write_text('{"id":10}')
        self.save = self.root / "Player" / "Saved" / "walk.sav"
        self.save.parent.mkdir(parents=True)
        self.save.write_text("keep")

    def reserve(self, n, verified=True):
        slot = self.slots / str(n)
        (slot / "Windows").mkdir(parents=True)
        (slot / "Windows/UnwrittenLands.exe").write_text("fixture")
        marker = json.dumps({"id": n})
        (slot / "receipt.json").write_text(marker)
        if verified:
            (self.evidence / f"{n:03}-verified.json").write_text(marker)
        else:
            (self.root / "active.json").write_text(marker)
        (self.evidence / f"{n:03}-files.json").write_text(json.dumps(manifest(slot)))

    def release(self, n=7, **kwargs):
        return release(self.root, n, lambda: False, dry_run=False, **kwargs)

    @unittest.skipUnless(__import__("os").name == "nt", "Windows worker locks")
    def test_only_confirmed_protected_request_frees_review(self):
        import Package as host
        from unittest.mock import patch
        job = {"id": 11, "sha": "test"}
        pending = self.root / "pending.json"
        active = self.root / "active.json"
        for path in (pending, self.evidence / "011-request.json"):
            path.write_text(json.dumps(job))
        folder = self.slots / "7/Windows/UnwrittenLands/Saved"
        folder.mkdir(parents=True)
        (folder/"player.sav").write_bytes(b"player")
        with patch.multiple(host, ROOT=self.root, PENDING=pending, ACTIVE=active,
                            LOG=self.evidence, SLOTS=self.slots, LATEST=self.root/"latest.json"), \
             patch.object(host, "preflight"), patch.object(host, "player_window"), \
             patch.object(host, "playing", return_value=False):
            self.assertFalse(host.review_during_deferral())
            host.worker()
            with host.lock("worker"), host.lock("registry"):
                self.assertEqual(host.load(pending), job)
                self.assertEqual(len(inventory(self.root)), 4)
                self.assertTrue(host.review_during_deferral())
                with self.assertRaises(RuntimeError):
                    self.release()
                self.assertEqual((folder/"player.sav").read_bytes(), b"player")
                active.write_text("{}")
                self.assertFalse(host.review_during_deferral())
                active.unlink()
                pending.write_text(json.dumps(dict(job,sha="different")))
                self.assertFalse(host.review_during_deferral())
                pending.write_text(json.dumps(job))
                folder.rename(self.root / "fixture")
                self.assertFalse(host.review_during_deferral())
                self.assertEqual((self.root/"fixture/player.sav").read_bytes(), b"player")

    def test_rotate_then_failure(self):
        self.assertEqual(release(self.root, 7, lambda: False), self.slots / "7")
        self.assertEqual(len(inventory(self.root)), 4)
        self.release()
        self.assertEqual(len(inventory(self.root)), 3)
        self.reserve(11, False)
        self.assertEqual(len(list(self.slots.iterdir())), 4)
        with self.assertRaises(RuntimeError):
            inventory(self.root)
        self.release(11, failed=True)
        self.assertEqual(set(inventory(self.root)), {8, 9, 10})
        self.assertEqual(self.save.read_text(), "keep")

    def test_owner_roster_preview_is_not_a_promoted_aspen_trial(self):
        self.release()
        self.reserve(11,False)
        slot=self.slots/'11'
        receipt="a"*64
        job={"id":11,"sha":"preview","lantern_test_preview":True,
             "owner_v7_roster_preview":True,
             "lantern_private":{"aspen_trial":True,"ground_sm5_sampler":True,"receipt_sha256":receipt}}
        gate={"id":11,"sha":"preview","status":"PASS","receipt_sha256":receipt,
              "evidence":{"aspen_trial":{"explicit":True,"owner_v7_roster_preview":True,"promotion_ready":False}}}
        (slot/'receipt.json').write_text(json.dumps(job))
        (self.root/'active.json').unlink()
        (self.evidence/'011-preview.json').write_text(json.dumps(job))
        (self.evidence/'011-lantern-gate.json').write_text(json.dumps(gate))
        (self.evidence/'011-files.json').write_text(json.dumps(manifest(slot)))
        self.assertEqual(set(inventory(self.root)),{8,9,10,11})
        self.assertEqual(json.loads((self.root/'latest.json').read_text())["id"],10)
        for patch in ({"owner_v7_roster_preview":False},{"receipt_sha256":"b"*64}):
            bad=dict(gate)
            if "owner_v7_roster_preview" in patch:
                bad["evidence"]={"aspen_trial":dict(gate["evidence"]["aspen_trial"],**patch)}
            else:bad.update(patch)
            (self.evidence/'011-lantern-gate.json').write_text(json.dumps(bad))
            with self.assertRaises(RuntimeError):inventory(self.root)

    def test_private_preview_counts_as_slot_not_stable_latest(self):
        self.release()
        self.reserve(11,False)
        slot=self.slots/'11'
        job={"id":11,"sha":"preview","lantern_test_preview":True}
        (slot/'receipt.json').write_text(json.dumps(job))
        (self.root/'active.json').unlink()
        (self.evidence/'011-preview.json').write_text(json.dumps(job))
        (self.evidence/'011-lantern-gate.json').write_text(json.dumps({"id":11,"sha":"preview","status":"PASS"}))
        (self.evidence/'011-files.json').write_text(json.dumps(manifest(slot)))
        self.assertEqual(set(inventory(self.root)),{8,9,10,11})
        self.assertEqual(json.loads((self.root/'latest.json').read_text())["id"],10)
        (self.evidence/'011-lantern-gate.json').write_text(json.dumps({"id":11,"sha":"wrong","status":"PASS"}))
        with self.assertRaises(RuntimeError):
            inventory(self.root)

    def test_qualified_aspen_trial_counts_as_nonstable_slot(self):
        self.release()
        self.reserve(11,False)
        slot=self.slots/'11'
        job={"id":11,"sha":"aspen","lantern_private":{"aspen_trial":True}}
        (slot/'receipt.json').write_text(json.dumps(job))
        (self.root/'active.json').unlink()
        (self.evidence/'011-aspen-trial-qualified.json').write_text(json.dumps(job))
        (self.evidence/'011-lantern-gate.json').write_text(json.dumps({"id":11,"sha":"aspen","status":"PASS"}))
        (self.evidence/'011-editor-wind-gate.json').write_text(json.dumps({"id":11,"sha":"aspen","status":"PASS"}))
        (self.evidence/'011-files.json').write_text(json.dumps(manifest(slot)))
        self.assertEqual(set(inventory(self.root)),{8,9,10,11})
        self.assertEqual(json.loads((self.root/'latest.json').read_text())["id"],10)
        (self.evidence/'011-editor-wind-gate.json').write_text(json.dumps({"id":11,"sha":"wrong","status":"PASS"}))
        with self.assertRaises(RuntimeError):inventory(self.root)

    def test_protected(self):
        for n in [8, 9, 10]:
            with self.assertRaises(RuntimeError):
                self.release(n)
        with self.assertRaises(RuntimeError):
            release(self.root, 7, lambda: True, dry_run=False)
        (self.root / "lease-7-10").touch()
        with self.assertRaises(RuntimeError):
            self.release()
        self.assertEqual(len(inventory(self.root)), 4)

    def test_failed_unverified_requires_manifest_and_exclusive_access(self):
        self.release()
        self.reserve(11, False)
        with self.assertRaises(RuntimeError):
            release(self.root, 11, lambda: True, failed=True, dry_run=False)
        (self.slots / "11" / "Windows" / "unexpected.txt").write_text("preserve")
        with self.assertRaises(RuntimeError):
            self.release(11, failed=True)
        self.assertEqual(len(list(self.slots.iterdir())), 4)
        self.assertEqual(self.save.read_text(), "keep")

    def test_unexpected_file(self):
        (self.slots / "7" / "precious").touch()
        with self.assertRaises(RuntimeError):
            self.release()
        self.assertTrue((self.slots / "7" / "precious").exists())

    def test_internal_save(self):
        (self.slots / "7" / "Saved").mkdir()
        with self.assertRaises(RuntimeError):
            self.release()

    def test_corrupt_pointer(self):
        (self.root / "latest.json").write_text('{"id":13}')
        with self.assertRaises(RuntimeError):
            self.release()

    def test_partial_removal(self):
        (self.slots / "7" / "Windows/UnwrittenLands.exe").unlink()
        with self.assertRaises(RuntimeError):
            self.release()

    def test_late_launch(self):
        checks = iter([False, True])
        with self.assertRaises(RuntimeError):
            release(self.root, 7, lambda: next(checks), dry_run=False)
        self.assertEqual(len(inventory(self.root)), 4)


if __name__ == "__main__":
    unittest.main()

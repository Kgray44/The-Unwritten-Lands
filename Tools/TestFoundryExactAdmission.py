"""Offline, temporary Git fixtures. No worker, editor, GUI or production queue."""

import argparse
import contextlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import Foundry as F
import FoundryAutoAdmission as A
import FoundryBatch as B
import FoundryExactAdmission as E
import FoundryScheduler as Q
import FoundrySchedulerState as S


class ExactTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        here = Path(tmp.name).resolve()
        self.repo = here / "checkout"
        self.repo.mkdir()
        self.root = here / "queue"
        self.calls = []
        from types import SimpleNamespace

        self.runner = SimpleNamespace(busy=self.busy, run=self.freeze, batch=self.batch)
        with contextlib.chdir(self.repo):
            F.git("init", "-q")
            F.git("remote", "add", "origin", "https://github.com/Kgray44/The-Unwritten-Lands.git")
            for k, v in [
                ("user.name", "Fixture"),
                ("user.email", "fixture@example.invalid"),
                ("commit.gpgsign", "false"),
            ]:
                F.git("config", k, v)
            F.git("commit", "--allow-empty", "-qm", "base")
            self.base = F.git("rev-parse", "HEAD")
            f = Path("Source/UnwrittenLands/Fixture/Example.cpp")
            f.parent.mkdir(parents=True)
            f.write_text("// fixture")
            F.git("add", str(f))
            F.git("commit", "-qm", "change")
            fields = dict.fromkeys(F.FIELDS, "default")
            args = argparse.Namespace(
                **fields,
                base=self.base,
                head="HEAD",
                depends=[],
                assets=[],
                tests=["Material"],
                sample=False,
            )
            self.record = F.submit(args, here / "offline")
        self.key = self.record.stem
        self.target = self.root / "Pending" / self.record.name
        for d in ("Pending", "Active", "Blocked", "Results", "Archive"):
            (self.root / d).mkdir(parents=True)
        self.routine = dict(
            id="fixture",
            baseline=self.base,
            profile="default",
            assets=[],
            cases=["Material"],
            max_batch=1,
            enabled=True,
            compatibility="default",
        )
        S.set_control(self.root, "paused", 0)
        S.register_routine(self.root, self.routine, 0)
        self.args = (self.root, self.record, self.repo, "fixture")
        self.state = E.review(*self.args)
        self.approval = self.state["approval"]

    def arm(self):
        self.assertEqual(self.state, E.arm(*self.args, self.approval))

    def arrive(self):
        self.arm()
        self.target.write_bytes(self.record.read_bytes())
        S.set_control(self.root, "auto", 1)

    def tick(self, **kw):
        with patch.object(Q, "HERE", self.repo):
            return Q.run_once(self.root, self.runner, **kw)

    def busy(self):
        return False

    def freeze(self, stage, c, started, attempt_dir):
        self.assertEqual(stage, "freeze")
        self.assertFalse(self.calls)
        self.calls.append(stage)
        B.freeze(
            self.base,
            [self.key + ":" + c["pins"][self.key]],
            "default",
            set(),
            repo=self.repo,
            root=self.root,
            record_hashes=c["record_sha256"],
            scheduler_claim=c["id"],
        )
        return 0

    def batch(self, c):
        return Q.inspect_batch(self.root, c)

    def test_disabled_specialized_first_in_registry(self):
        import FoundryFirstValleyReview as V

        reg = S.registry(self.root)
        dormant = dict(self.routine, id="archived", kind=V.KIND, enabled=False,
                       compatibility=V.COMPATIBILITY, cases=[V.CASE], reviewed_source="f"*40)
        reg["routines"][dormant["id"]] = dormant
        S.atomic(S.directory(self.root) / "Registry.json", reg)
        self.assertEqual(next(iter(S.registry(self.root)["routines"])), "archived")
        self.assertEqual(S.enabled_routines(reg), {"fixture": self.routine})
        with self.assertRaises(ValueError):
            S.valid_routine(dormant)
        with self.assertRaises(ValueError):
            self.arm()  # the complete registry bytes changed
        self.state = E.review(*self.args)
        self.approval = self.state["approval"]
        self.arrive()
        self.assertEqual(self.tick(), "ready")
        self.assertEqual(self.calls, ["freeze"])
        self.assertEqual(S.registry(self.root)["routines"]["archived"], dormant)

    def test_no_short_circuit_or_unknown_dormant_entries(self):
        import FoundryFirstValleyReview as V

        r = dict(self.routine, id="other", kind=V.KIND, enabled=False,
                 compatibility=V.COMPATIBILITY, cases=[V.CASE], reviewed_source="a"*40)
        for changes in (dict(enabled=True), dict(enabled=0), dict(kind="unknown"),
                        dict(command="forbidden"), dict(max_batch=True), dict(id="mismatch"),
                        dict(reviewed_source="short"), dict(cases=["Material"]), dict(assets=["x"])):
            for first in (True, False):
                entries = [("other", dict(r, **changes)), ("fixture", self.routine)]
                reg = dict(version=1, generation=1, routines=dict(entries if first else entries[::-1]))
                with self.subTest(changes=changes, first=first), self.assertRaises(ValueError):
                    S.enabled_routines(reg)
        self.assertFalse(S.enabled_routines(dict(version=1, generation=1, routines={"other": r})))

    def test_windows_wake_distinguishes_arrival_from_timeout(self):
        import os
        import threading

        if os.name != "nt":
            self.skipTest("Windows directory notification")
        self.assertEqual(Q.wait_change(self.root, .2), "timeout")
        staged = self.root.parent / "arrival"
        staged.write_bytes(self.record.read_bytes())
        timer = threading.Timer(.4, staged.rename, args=(self.target,))
        timer.start()
        try:
            self.assertEqual(Q.wait_change(self.root, 5), "notification")
        finally:
            timer.join()
        self.assertEqual(self.target.read_bytes(), self.record.read_bytes())

    def test_freeze_and_retire(self):
        self.arrive()
        self.assertEqual(self.tick(), "ready")
        (c,) = S.records(self.root, "Claims").values()
        (g,) = S.records(self.root, "Grants").values()
        self.assertEqual(g["admitted_by"], "exact")
        self.assertEqual(c["id"], g["claim"])
        self.assertEqual(c["stage"], "prepare")
        E.dispatch(self.root, self.state, c, c["id"], Q.STAGES, self.repo)
        self.assertEqual(c["pending_semantic_sha256"][self.key], self.state["pins"]["semantic"])
        self.assertFalse(Q.plan_candidates(self.root)[0])
        self.target.write_bytes(self.record.read_bytes())
        S.set_control(self.root, "paused", 2)
        self.assertEqual(self.tick(), "paused")
        E.disarm(self.root, self.approval)
        self.assertIsNone(E.current(self.root))
        with self.assertRaises(ValueError):
            S.retry(self.root, c["id"], 1)
        self.target.unlink()
        with self.assertRaises(ValueError):
            self.arm()
        self.assertEqual(self.calls, ["freeze"])

    def test_stage_only_cli(self):
        import sys
        import types

        fields = [part for field in F.FIELDS for part in ("--" + field, "default")]
        argv = [
            "FoundryExactAdmission.py",
            "stage",
            "--base",
            self.base,
            "--tests",
            "Material",
            *fields,
        ]
        lease = types.SimpleNamespace(reserve=lambda *_: None)
        with (
            patch.object(F, "ROOT", self.root),
            patch.object(sys, "argv", argv),
            patch.dict(sys.modules, {"UnrealLease": lease}),
            contextlib.chdir(self.repo),
        ):
            E.main()
        (staged,) = (self.root.parent / "ExactStaging" / "Pending").glob("*.json")
        self.assertEqual(
            E.review(self.root, staged, self.repo, "fixture")["pins"]["id"], staged.stem
        )
        self.assertFalse(list((self.root / "Pending").iterdir()))

    def test_wrong_approval_or_checkout(self):
        with self.assertRaises(ValueError):
            E.arm(*self.args, "0" * 64)
        with self.assertRaises(ValueError):
            E.review(self.root, self.record, self.root, "fixture")
        self.assertIsNone(E.current(self.root))

    def test_controls(self):
        self.arm()
        self.target.write_bytes(self.record.read_bytes())
        self.assertEqual(self.tick(), "paused")
        S.set_control(self.root, "manual", 1)
        self.assertEqual(self.tick(), "exact-manual-hold")
        S.set_control(self.root, "auto", 2)
        self.assertEqual(self.tick(manual=True), "exact-manual-hold")
        self.assertEqual(A.scan(self.root), [])
        with self.assertRaises(ValueError):
            S.request_run(self.root, 3)
        with self.assertRaises(ValueError):
            S.admit(self.root, self.key, self.state["pins"]["commit"], "fixture")
        self.assertFalse(S.records(self.root, "Grants"))

    def test_must_pause_and_stage_offline(self):
        S.set_control(self.root, "manual", 1)
        with self.assertRaises(ValueError):
            self.arm()
        S.set_control(self.root, "paused", 2)
        self.target.write_bytes(self.record.read_bytes())
        with self.assertRaises(ValueError):
            self.arm()

    def test_different_id(self):
        self.arm()
        other = "1" * 32
        S.atomic(self.target.with_name(other + ".json"), dict(S.load(self.record), id=other))
        S.set_control(self.root, "auto", 1)
        self.assertEqual(self.tick(), "exact-idle")
        self.assertFalse(S.records(self.root, "Grants"))

    def test_registry_drift(self):
        self.arrive()
        path = S.directory(self.root) / "Registry.json"
        path.write_bytes(path.read_bytes() + b" ")
        with self.assertRaisesRegex(ValueError, "registry changed"):
            self.tick()

    def test_dirty_source(self):
        self.arrive()
        (self.repo / "extra").touch()
        with self.assertRaisesRegex(ValueError, "Dirty"):
            self.tick()
        self.assertFalse(S.records(self.root, "Grants"))

    def test_changed_origin(self):
        self.arrive()
        F.git("remote", "set-url", "origin", "different", cwd=self.repo)
        with self.assertRaisesRegex(ValueError, "origin"):
            self.tick()

    def test_standing_overlap(self):
        self.arrive()
        S.atomic(A.policy_file(self.root), dict(policies={"other": dict(enabled=True)}))
        with self.assertRaisesRegex(ValueError, "standing"):
            self.tick()

    def test_bytes_and_semantics(self):
        self.arrive()
        self.target.write_bytes(self.record.read_bytes() + b" ")
        with self.assertRaisesRegex(ValueError, "Submission changed"):
            self.tick()
        with self.assertRaisesRegex(ValueError, "Submission changed"):
            E.validate(
                self.root,
                self.state,
                dict(S.load(self.record), description="changed"),
                self.state["pins"]["raw"],
            )
        self.assertFalse(S.records(self.root, "Grants"))

    def test_crash_after_reservation(self):
        self.arrive()
        S.atomic(E.marker(self.root, self.key), dict(approval=self.approval, claim="2" * 32))
        self.assertEqual(self.tick(), "exact-idle")
        self.assertFalse(S.records(self.root, "Grants"))

    def test_claim_race(self):
        self.arrive()
        real = B.freeze

        def changed(*args, **kw):
            self.target.write_bytes(self.record.read_bytes() + b" ")
            return real(*args, **kw)

        with (
            patch.object(B, "freeze", changed),
            self.assertRaisesRegex(ValueError, "No compatible"),
        ):
            self.tick()
        self.assertFalse(list((self.root / "Active").iterdir()))
        self.assertEqual(self.tick(), "exact-idle")
        self.assertEqual(self.calls, ["freeze"])


if __name__ == "__main__":
    unittest.main()

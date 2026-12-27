"""Public, portable First Valley receipt checks using only generated fixtures."""

import hashlib
from pathlib import Path
import tempfile
import unittest

import FoundryFirstValleyReview as V


class ReviewTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name).resolve()
        self.actions = V.fixed_actions()
        self.run = "c" * 32
        self.source = "a" * 40
        self.combined = "b" * 40
        self.batch = "e" * 32
        self.token = "d" * 32
        self.dll = "f" * 64
        self.build = "a" * 64
        self.plan = dict(
            schema="foundry-first-backend-core-plan/v1",
            stage="run",
            batch=self.batch,
            source=self.combined,
            reviewed_union=self.source,
            run=self.run,
            token=self.token,
            profile=V.profile(self.root, self.run).as_posix(),
            publication_authority=False,
            owner_activation=False,
            reviewed_source_files=V.REVIEWED_FILES,
            core_cache=str(self.root / "IntegrationNative"),
            actions=self.actions,
            max_duration_ms=300000,
            dll_sha256=self.dll,
            build_sha256=self.build,
        )
        rows = []
        for i, a in enumerate(self.actions):
            menu = {
                0: "title",
                1: "title",
                2: "destination",
                10: "pause",
                12: "title",
                13: "title",
            }.get(i, "none")
            state = dict(
                ready=True,
                menu=menu,
                world="first_valley" if 4 <= i <= 10 else "windward",
                position_cm=[100 if i >= 7 else 0, 0, 0],
                yaw_deg=15 if i >= 8 else 0,
            )
            rows.append(
                dict(
                    action_id=a["id"],
                    kind=a["kind"],
                    status="pass",
                    state=state,
                    screenshot={} if a["kind"] == "screenshot" else None,
                )
            )
        self.result = dict(outcome="pass", actual_exit=0, receipts=rows)

    def check(self, plan):
        V.exact_core_plan(
            plan,
            "run",
            self.batch,
            self.combined,
            self.run,
            self.token,
            self.dll,
            self.build,
            self.source,
            self.root,
        )

    def test_fixed_route(self):
        self.check(self.plan)
        self.assertEqual(V.route(self.result)["move_cm"], 100)
        self.assertEqual(V.route(self.result)["screenshots"], 3)

    def test_no_source_substitution(self):
        for field in (
            "source",
            "reviewed_union",
            "profile",
            "token",
            "run",
            "batch",
            "build_sha256",
            "dll_sha256",
            "core_cache",
            "reviewed_source_files",
            "actions",
            "owner_activation",
            "publication_authority",
        ):
            with self.subTest(field=field), self.assertRaises(ValueError):
                self.check(dict(self.plan, **{field: True}))

    def test_reject_partial_or_wrong_exit(self):
        for value in (False, 1, None):
            with self.assertRaises(ValueError):
                V.route(dict(self.result, actual_exit=value))
        with self.assertRaises(ValueError):
            V.route(dict(self.result, receipts=self.result["receipts"][:-1]))

    def test_reject_fake_motion_or_return(self):
        for index, field, value in [
            (7, "position_cm", [0, 0, 0]),
            (8, "yaw_deg", 37.5),
            (5, "ready", False),
            (12, "world", "first_valley"),
            (13, "menu", "pause"),
        ]:
            state = self.result["receipts"][index]["state"]
            original = state[field]
            state[field] = value
            with self.assertRaises(ValueError):
                V.route(self.result)
            state[field] = original

    def test_receipt_digest_and_duplicate_key(self):
        p = self.root / "session.json"
        p.write_bytes(b'{"ok":true}')
        h = hashlib.sha256(p.read_bytes()).hexdigest()
        self.assertTrue(V.read(p, h)["ok"])
        p.write_bytes(b'{"ok":true,"ok":false}')
        with self.assertRaises(ValueError):
            V.read(p, h)
        with self.assertRaises(ValueError):
            V.read(p, hashlib.sha256(p.read_bytes()).hexdigest())

    def test_git_identity(self):
        def git(*args):
            return V.F.git(*args, cwd=self.root)

        git("init", "-q")
        git("config", "user.name", "Fixture")
        git("config", "user.email", "fixture@example.invalid")
        git("config", "commit.gpgsign", "false")
        git("commit", "--allow-empty", "-qm", "base")
        base = git("rev-parse", "HEAD")
        (self.root / "fixture.cpp").write_text("// source")
        git("add", "fixture.cpp")
        git("commit", "-qm", "change")
        head = git("rev-parse", "HEAD")
        tree = git("rev-parse", "HEAD^{tree}")
        V.source_check(self.root, base, head, head, tree, ["fixture.cpp"])
        for wrong, files in [(tree, ["other.cpp"]), ("0" * 40, ["fixture.cpp"])]:
            with self.assertRaises(ValueError):
                V.source_check(self.root, base, head, head, wrong, files)


if __name__ == "__main__":
    unittest.main()

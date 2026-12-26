import argparse
import contextlib
import json
import os
from pathlib import Path
import tempfile
import unittest

from Foundry import FIELDS, git, submit
from FoundryBatch import freeze
from FoundryResults import outcomes


class BatchTest(unittest.TestCase):
    def test_exact_stack(self):
        with tempfile.TemporaryDirectory() as d, contextlib.chdir(d):
            repo = Path.cwd()
            root = repo/"queue"
            git("init", "-q")
            git("remote", "add", "origin", "https://github.com/Kgray44/The-Unwritten-Lands.git")
            git("config", "user.email", "local@example.invalid")
            git("config", "user.name", "Local test")
            git("config", "commit.gpgsign", "false")
            git("commit", "-q", "--allow-empty", "-m", "base")
            base = git("rev-parse", "HEAD")

            def change(name, content, parent=base, deps=None, sample=False):
                git("switch", "--detach", "-q", parent)
                Path(name).write_text(content)
                git("add", name)
                git("commit", "-qm", "change")
                args = argparse.Namespace(**dict.fromkeys(FIELDS, "default"), base=parent,
                                          head="HEAD", depends=deps or [], assets=[],
                                          tests=["check"], sample=sample)
                path = submit(args, root)
                return path.stem+":"+json.loads(path.read_text())["commit"]

            a = change("a.cpp", "a")
            b = change("b.cpp", "b")
            clash = change("a.cpp", "different")
            linked = change("a.cpp", "linked", a.split(":")[1], [a[:32]])
            missing = change("e.cpp", "missing", deps=["absent"])
            sample = change("c.cpp", "sample", sample=True)
            os.replace(root/"Archive"/(sample[:32]+".json"), root/"Pending"/(sample[:32]+".json"))
            later = change("d.cpp", "later")
            head = git("rev-parse", "HEAD")
            batch = freeze(base, [a, clash, missing, linked, sample, b], "default", set(), repo, root)
            self.assertEqual(batch["ids"], [p[:32] for p in (a, linked, b)])
            self.assertEqual(git("show", batch["combined"]+":a.cpp"), "linked")
            self.assertEqual(git("show", batch["combined"]+":b.cpp"), "b")
            self.assertEqual(git("rev-list", "--count", base+".."+batch["combined"]), "3")
            self.assertEqual(git("rev-parse", "HEAD"), head)
            self.assertEqual([p.stem for p in (root/"Pending").glob("*.json")], [later[:32]])
            self.assertEqual(len(list((root/"Blocked").glob("*.reason.json"))), 3)


class SessionTest(unittest.TestCase):
    cases = ["Fault", "Quartermaster"]
    log = """FOUNDRY_BEGIN pid=12 index=0 case=Fault world=1 clean=1
FOUNDRY_RESULT pid=12 index=0 case=Fault phase=Write outcome=fail seconds=0.03 detail=injected
FOUNDRY_BEGIN pid=12 index=1 case=Quartermaster world=2 clean=1
FOUNDRY_RESULT pid=12 index=1 case=Quartermaster phase=Write outcome=pass seconds=0.03 detail=exact custody
FOUNDRY_END pid=12 count=2
LogExit: Exiting."""

    def test_recovery(self):
        results = outcomes(self.log, 12, self.cases, "Write", 1)
        self.assertEqual(results["Fault"]["failure"], "injected")
        self.assertEqual(results["Quartermaster"]["outcome"], "pass")

    def test_editor_exit_and_slate_ensure(self):
        log = self.log.replace("FOUNDRY_RESULT pid=12 index=0", "Ensure condition failed: Slate\nFOUNDRY_RESULT pid=12 index=0").replace("outcome=fail", "outcome=pass")
        results = outcomes(log, 12, self.cases, "Write", 0)
        self.assertEqual(results["Fault"]["outcome"], "fail")
        self.assertEqual(results["Quartermaster"]["outcome"], "pass")
        self.assertEqual(outcomes(self.log, 12, self.cases, "Write", 0)["Fault"]["outcome"], "fail")

    def test_contamination(self):
        for log in (self.log*2, self.log.replace("pid=12", "pid=13", 1),
                    self.log.replace("index=1", "index=2"), self.log.replace("clean=1", "clean=0"),
                    self.log.replace("phase=Write", "phase=Read"), self.log[:-20]):
            self.assertEqual(outcomes(log, 12, self.cases, "Write", 1)["Quartermaster"]["outcome"], "fail")
        for pid, code, expected in ((12, 75, "interrupted"), (12, 124, "interrupted"), (None, 75, "blocked")):
            self.assertEqual(outcomes(self.log, pid, self.cases, "Write", code)["Fault"]["outcome"], expected)


if __name__ == "__main__":
    unittest.main()

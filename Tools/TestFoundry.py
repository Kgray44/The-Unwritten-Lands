import argparse
import contextlib
import json
import os
from pathlib import Path
import tempfile
import unittest

from Foundry import FIELDS, git, submit
from FoundryBatch import freeze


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


if __name__ == "__main__":
    unittest.main()

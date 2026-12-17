"""Dry applications use only the reviewed public sources from Git or this checkout."""
import hashlib
from pathlib import Path
import subprocess
import tempfile
import unittest

from . import Banks, Trial as t


def populate(base, revision):
    for name in [*t.PINS, *([t.TERMS] if revision == Banks.INTEGRATED else [])]:
        path = t.SOURCE / name
        data = subprocess.check_output(["git", "show", revision+":"+path.as_posix()], cwd=t.ROOT)
        (base/path).parent.mkdir(parents=True, exist_ok=True)
        (base/path).write_bytes(data)


def unguarded(text):
    result = []
    skip = False
    inserted = False
    for line in text.splitlines(True):
        if line.rstrip() == t.GUARD:
            inserted = skip = True
        elif inserted and line.rstrip() == "#else":
            skip = False
        elif inserted and line.rstrip() == "#endif":
            inserted = skip = False
        elif not skip:
            result.append(line)
    return "".join(result)


class Integration(unittest.TestCase):
    def test_reference_header_is_pinned_and_namespaced(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            Banks.stage(root)
            prior = (root/"PriorCoast.h").read_bytes()
            self.assertIn(b"namespace PriorCoast", prior)
            current = (root/"CoastRill.h").read_bytes()
            self.assertIn(b"namespace Coast", current)
            self.assertTrue((root/"CoastEstuary.h").is_file())
            self.assertTrue((root/"Performance/Ground/BedLayout.h").is_file())
            with self.assertRaises(ValueError):
                Banks.prior(current)

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def test_exact_legacy_and_shelf_inputs(self):
        for revision in ("e53fe364d568e5af688b13b981af7f1f1f6536b8", "cac59cef77def3fa1931961e137bce5a9bf4127d",
                         "07444595d0def9d441040e4679dbcf886512a801", Banks.INTEGRATED):
            populate(self.root, revision)
            originals, changed = t.change(self.root)
            self.assertEqual(set(changed), {t.HEADER, t.CREEK, *t.HELPERS})
            for file in (t.HEADER, t.CREEK):
                self.assertEqual(unguarded(changed[file]), originals[file])
            self.assertLess(changed[t.HEADER].index("CreekIndex.h"), changed[t.HEADER].index("Horizon.generated.h"))
            creek = changed[t.CREEK]
            offsets = [creek.index(key) for key in ("Layout.Finish", "CreekNodes.Begin", "CreekNodes.Add",
                                                    "Coast::RillPatch", "CreekNodes.Complete", "GENESIS_BED_LAYOUT")]
            self.assertEqual(offsets, sorted(offsets))
            self.assertEqual(creek.split("const double HA=A->W")[1], originals[t.CREEK].split("const double HA=A->W")[1])
            diff = t.generate(self.root)
            self.assertEqual(diff.count("+++ b/"), 4)
            self.assertNotIn("#line ", diff)
            subprocess.run(["git", "apply", "--check", "-"], cwd=self.root, input=diff.encode(), check=True)
            self.assertFalse((self.root/t.SOURCE/t.HELPERS[0]).exists())

    def test_053_preserves_the_integrated_segment_table(self):
        populate(self.root, Banks.INTEGRATED)
        before, changed = t.change(self.root)
        for position in (before, changed):
            creek = position[t.CREEK]
            self.assertEqual(creek.count("H*.01,Range.X,Range.Y,Reaches)"), 1)
            self.assertEqual(creek.count("Rows.Empty();"), 1)
        self.assertLess(changed[t.CREEK].index("Rows.Empty();"), changed[t.CREEK].index("CreekNodes.Complete"))
        (self.root/t.SOURCE/t.TERMS).write_text("modified terms")
        with self.assertRaises(ValueError):
            t.change(self.root)

    def test_existing_helpers_and_collision(self):
        populate(self.root, "cac59cef77def3fa1931961e137bce5a9bf4127d")
        for name in t.HELPERS:
            target = self.root/t.SOURCE/name
            target.parent.mkdir(exist_ok=True, parents=True)
            target.write_bytes((t.ROOT/t.SOURCE/name).read_bytes())
        diff = t.generate(self.root)
        self.assertEqual(diff.count("+++ b/"), 2)
        subprocess.run(["git", "apply", "--check", "-"], cwd=self.root, input=diff.encode(), check=True)
        target.write_text("other work")
        with self.assertRaises(ValueError):
            t.generate(self.root)
        self.assertEqual(target.read_text(), "other work")

    def test_source_mixture_is_rejected(self):
        populate(self.root, "e53fe364d568e5af688b13b981af7f1f1f6536b8")
        old = t.read(self.root/t.SOURCE/t.HEADER)
        populate(self.root, "cac59cef77def3fa1931961e137bce5a9bf4127d")
        target = self.root/t.SOURCE/t.HEADER
        target.write_text(old, encoding="utf8")
        self.assertEqual(hashlib.sha256(t.read(target).encode()).hexdigest(), t.PINS[t.HEADER])
        with self.assertRaises(ValueError):
            t.generate(self.root)
        target.write_text("new revision")
        with self.assertRaises(ValueError):
            t.generate(self.root)

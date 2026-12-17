"""Synthetic role aggregates and the print-only 073 trial."""
from hashlib import sha256
import subprocess
import unittest

from . import Receipt, StagePatch as patch
from .TestKeys import sample, KEY, COMMAND

STAGE = ("GENESIS_TILE_STAGES role=host n=4 scans=2 removed=2 destroyed=1 generated=2 batches=2 plants=12 "
         "update=80.000000 peak=35.000000 retire=10.000000 place=30.000000 setup=10.000000 "
         "reg=6.000000 submit=2.000000")


def fixture():
    text, header, rows = sample()
    for role in ("host", "peer"):
        label = KEY.replace("host", role)
        text = text.replace(label, STAGE.replace("host", role)+"\n"+label)
    return text, header, rows


class Stages(unittest.TestCase):
    def test_editor_diff(self):
        delta = patch.patch()
        self.assertEqual(delta.count("--- a/"), 8)
        root = patch.ObserverPatch.ViewTrial.ROOT
        expected = {"073": "4d29482732a4add056c50ad37740bbaae21ad7ab8f02928b6ef8605834a84366",
                    "074": "cd6cf44228b0495b4eb27258b68110586b7476b023a2587b12450ef0f5e77199"}
        expected["075"] = expected["074"]
        expected["076"] = "83987824d4e7448186223339142c570bbf1f5bebfe85fe7ed006380430689786"
        expected["077"] = expected["076"]
        self.assertEqual(sha256(delta.encode()).hexdigest(), expected[patch.verify_sources(root)])
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                       input=delta.encode(), cwd=root, check=True, timeout=10)
        path = patch.KeyPatch.ISLAND
        text = (root/path).read_text(encoding="utf8")
        def offsets(s):
            return [i for i, row in enumerate(s.splitlines()) if "GENERATED_BODY" in row]
        self.assertTrue(offsets(text))
        self.assertEqual(offsets(text), offsets(patch.generate(path, text)))
        for path in patch.PINS:
            with self.assertRaises(ValueError):
                patch.generate(path, "drift")

    def test_arms(self):
        cmd = COMMAND+" -PerceptionKeys -PerceptionStages"
        Receipt.control(cmd, True, True, True)
        for bad in (cmd.replace("-PerceptionKeys", ""), cmd+" -PerceptionStages", cmd+" -RootAudit",
                    cmd+" -MeadowAudit", cmd+" -StoneAudit", cmd+" -WorkAudit", cmd+" -PairTrace"):
            with self.assertRaises(ValueError):
                Receipt.control(bad, True, True, True)
        for mode in ((True, True, False), (True, False, True), (False, True, True)):
            with self.assertRaises(ValueError):
                Receipt.verify(*fixture(), *mode)
            with self.assertRaises(ValueError):
                Receipt.control(cmd, *mode)
        with self.assertRaises(ValueError):
            Receipt.verify(*sample(), True, True, True)

    def test_temporal_totals(self):
        report = Receipt.verify(*fixture(), True, True, True)
        self.assertEqual(report["mode"], "stages")
        for role in ("host", "peer"):
            data = report[role]["stages"]
            self.assertEqual(data["unchanged"], 2)
            self.assertEqual(data["mean_update_us"], 20.)
            self.assertEqual(data["per_call_us"], dict(retire=5., place=15., setup=5., reg=3., submit=1.))
            self.assertIsNone(data["gpu_us"])
            self.assertIsNone(data["saved_us"])

    def test_quiet(self):
        text, header, rows = fixture()
        quiet = ("GENESIS_TILE_STAGES role=host n=4 scans=0 removed=0 destroyed=0 generated=0 batches=0 plants=0 "
                 "update=8.000000 peak=3.000000 retire=0.000000 place=0.000000 setup=0.000000 "
                 "reg=0.000000 submit=0.000000")
        steady = ("GENESIS_TILE_KEYS role=host n=4 start=3 end=3 peak=3 keys=12 bare=3 "
                  "added=0 removed=0 burst=0 plants=0 returned=0 same=0 same_bare=0 matched_plants=0 "
                  "resized=0 expired=0 evicted=0 total_us=4.000000 max_us=1.500000")
        text = text.replace(STAGE, quiet).replace(KEY, steady)
        report = Receipt.verify(text, header, rows, True, True, True)
        self.assertTrue(all(x is None for x in report["host"]["stages"]["per_call_us"].values()))
        self.assertEqual(report["peer"]["stages"]["per_call_us"]["submit"], 1.)
        with self.assertRaises(ValueError):
            Receipt.verify(text.replace("reg=0.", "reg=1."), header, rows, True, True, True)

    def test_evidence_rejections(self):
        log, header, rows = fixture()
        for before, after in ((STAGE, ""), (STAGE, STAGE+"\n"+STAGE), (STAGE, STAGE.replace("host", "peer")),
                              (STAGE+"\n"+KEY, KEY+"\n"+STAGE), ("n=4 scans", "n=5 scans"),
                              ("scans=2", "scans=1"), ("scans=2", "scans=6"), ("removed=2", "removed=1"),
                              ("generated=2", "generated=0"), ("plants=12", "plants=10"), ("destroyed=1", "destroyed=3"),
                              ("batches=2", "batches=0"), ("batches=2", "batches=3"), ("peak=35.", "peak=18."),
                              ("peak=35.", "peak=90."), ("submit=2.", "submit=60."), ("place=30.", "place=nan."),
                              ("resized=0", "resized=1")):
            with self.subTest(before=before, after=after), self.assertRaises(ValueError):
                Receipt.verify(log.replace(before, after, 1), header, rows, True, True, True)

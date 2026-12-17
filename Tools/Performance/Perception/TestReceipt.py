"""Synthetic O11 test vectors. Nothing here constitutes a captured view."""
import io
import json
import subprocess
import unittest

from . import ObserverPatch as patch, Receipt
from ..Atmosphere import Opening
from ..Observatory.TestViewEvidence import fixture


HOST = ("GENESIS_PERCEPTION role=host n=4 empty=1 components=9 instances=87 "
        "potential=3 outside=3 unknown=3 total_us=26.000000 max_us=8.000000")
PEER = HOST.replace("host", "peer")
COMMAND = Opening.WREN_FLAGS.replace("PORT", "6411")+" -SettlePair -ViewAudit -PerceptionAudit"


class Observer(unittest.TestCase):
    def test_patch_matches_reviewed_blobs(self):
        delta = patch.patch()
        self.assertEqual(delta.count("--- a/"), 4)
        self.assertEqual(delta.count("BeginRenderViewFamily"), 1)
        self.assertIn("PerceptionAudit", delta)
        self.assertIn("IsInGameThread()", delta)
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                       input=delta.encode(), cwd=patch.ViewTrial.ROOT, check=True, timeout=15)
        for name in patch.PINS:
            with self.assertRaises(ValueError):
                patch.generate(name, "changed")

    def test_arms_are_disjoint(self):
        Receipt.control(COMMAND, True)
        Receipt.control(COMMAND.removesuffix(" -PerceptionAudit"), False)
        for command in (COMMAND.replace("-ViewAudit", ""), COMMAND.replace("-SettlePair", ""),
                        COMMAND+" -PerceptionAudit", COMMAND+" -game", COMMAND+" -PairTrace",
                        COMMAND+" -ViewAudit", COMMAND.replace("-W", "-X")):
            with self.assertRaises(ValueError):
                Receipt.control(command, True)
        with self.assertRaises(ValueError):
            Receipt.control(COMMAND, False)
        with self.assertRaises(ValueError):
            Opening.wren_control(COMMAND, settled=True)

    def test_private_controls_and_unknowns(self):
        text, header, rows = fixture()
        self.assertEqual(Receipt.verify(text, header, rows, False)["mode"], "views_only")
        text = text.replace("GENESIS_VIEW_AUDIT role=host", HOST+"\n"+PEER+"\nGENESIS_VIEW_AUDIT role=host")
        result = Receipt.verify(text, header, rows, True)
        self.assertNotIn("private", json.dumps(result))
        self.assertIsNone(result["peer"]["visible"])
        self.assertIsNone(result["host"]["avoided_work"])
        self.assertEqual(result["host"]["mean_us"], 6.5)
        with self.assertRaises(ValueError):
            Receipt.verify(text, header, rows, False)
        for old, new in ((PEER, ""), (PEER, HOST), ("n=4 empty", "n=3 empty"),
                         ("instances=87", "instances=8"), ("potential=3", "potential=4"),
                         ("empty=1", "empty=4"), ("max_us=8", "max_us=1"),
                         ("max_us=8", "max_us=NaN"), ("total_us=26", "total_us=2"),
                         (HOST, HOST+"\n"+HOST), ("role=host n=4 view", "role=peer n=4 view")):
            with self.assertRaises(ValueError):
                Receipt.verify(text.replace(old, new, 1), header, rows, True)
        rows[4][-1] = "1"
        with self.assertRaises(ValueError):
            Receipt.verify(text, header, rows, True)

    def test_profile_provenance(self):
        uid = "a"*32
        data = ("EVENTS,FrameTime\n"+",17\n"*14+"EVENTS,FrameTime\n"
                "[HasHeaderRowAtEnd],1,[csvid],"+uid+",[csvmaxfilebytesreached],0,[commandline],"+COMMAND+"\n")
        _, rows = Receipt.read_profile(io.StringIO(data), uid, True)
        self.assertEqual(len(rows), 14)
        for bad in (data.replace(uid, "other"), data.replace(uid, uid+",[csvid],"+uid),
                    data.replace(",0,", ",1,"), data+"more\n", data.replace(" -ViewAudit", "")):
            with self.assertRaises(ValueError):
                Receipt.read_profile(io.StringIO(bad), uid, True)

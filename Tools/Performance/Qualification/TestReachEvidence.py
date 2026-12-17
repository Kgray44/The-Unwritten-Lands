import unittest

from . import ReachEvidence as replays


STAMP = "GENESIS_REACH count=151 nodes=68465 verify=1 mismatches=0 capacity_bytes=8456\n"
BED = "GENESIS_BED_LAYOUT planned=1 patches=263 nodes=68465 fans=132 indices=802788 scratch_bytes=68689\n"
FLOW = "GENESIS_CREEK length_m=219.20 vertices=68465 tris=21505 reverse=301 ms=40.81\n"
JOIN = "GENESIS_PAIR joined session\n"
LOG = (BED+FLOW+STAMP)*3+JOIN


class Reach(unittest.TestCase):
    def test_drift_requires_all_observers(self):
        flags = "-ReachAudit -CreekFlowPair -CreekLensPair -CloudMips"
        tag = "GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices=68465 bytes=8456 walk_ms=30.0000\n"
        bank = "GENESIS_BANK_PAIR PASS wet=1611 reverse=44 dry=3177\n"
        text = LOG.replace(STAMP, tag).replace(JOIN, bank+JOIN)+"GENESIS_LENS PASS\n"
        replays.control(flags, "audit", drift_probe=True)
        replays.control(flags+" -CloudShadowPulse", "audit", drift_probe=True, shadow_pulse=True)
        with self.assertRaises(ValueError):
            replays.control(flags, "audit", drift_probe=True, shadow_pulse=True)
        with self.assertRaises(ValueError):
            replays.control(flags+" -CloudShadowPulse", "audit", drift_probe=True)
        self.assertEqual(replays.verify(text, "audit", drift_probe=True)["walk_ms"], [30.]*3)
        for flag in flags.split():
            for line in (flags.replace(flag, ""), flags+" "+flag):
                with self.assertRaises(ValueError):
                    replays.control(line, "audit", drift_probe=True)
        for arm in ("terms", "verify", "stock", None):
            with self.assertRaises(ValueError):
                replays.control(flags, arm, drift_probe=True)
        for bad in (text+bank, text.replace(bank, ""), text+"GENESIS_SHADOW_PULSE"):
            with self.assertRaises(ValueError):
                replays.verify(bad, "audit", drift_probe=True)
        with self.assertRaises(ValueError):
            replays.verify(text, "audit")

    def test_adopted_053_reach_requires_separate_audit(self):
        tag = "GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices=68465 bytes=8456 walk_ms=29.9590\n"
        text = LOG.replace(STAMP, tag)
        replays.control("-ReachAudit", "audit")
        result = replays.verify(text, "audit")
        self.assertEqual(result["walk_ms"], [29.959]*3)
        self.assertIsNone(result["checked_nodes"])
        for flag in ("-ReachImmediate", "-ReachAudit", "-ReachVerify", "-Hidden=-ReachAudit"):
            with self.assertRaises(ValueError):
                replays.control(flag, None)
        for a, b in (("prepared=1", "prepared=0"), ("verify=0", "verify=1"), ("mismatches=0", "mismatches=7"),
                     ("bytes=8456", "bytes=0"), ("29.9590", "42.0000"), (tag, STAMP)):
            with self.assertRaises(ValueError):
                replays.verify(text.replace(a, b, 1), "audit")

    def test_isolate_experiments(self):
        for arm, selector in (("verify", "-ReachVerify"), ("terms", "-ReachTerms")):
            line = "UE -unattended "+selector
            replays.control(line, arm)
            for extra in ("=0", " -ReachVerify", " -ReachTerms", "Extra"):
                with self.assertRaises(ValueError):
                    replays.control(line+extra, arm)
            for other in (None, "stock", "terms" if arm == "verify" else "verify"):
                with self.assertRaises(ValueError):
                    replays.control(line, other)
        replays.control("UE", "stock")
        with self.assertRaises(ValueError):
            replays.control("UE", "terms")

    def test_verification_cannot_set_timings(self):
        report = replays.verify(LOG, "verify")
        self.assertEqual(report["checked_nodes"], 205395)
        self.assertIsNone(report["build_ms"])
        self.assertEqual(report["capacity_bytes"], [8456]*3)
        trial = replays.verify(LOG.replace("verify=1", "verify=0"), "terms")
        self.assertIsNone(trial["checked_nodes"])
        self.assertEqual(trial["build_ms"], [40.81]*3)
        stock = replays.verify(LOG.replace(STAMP, ""), "stock")
        self.assertEqual(stock["build_ms"], trial["build_ms"])
        self.assertIsNone(replays.verify("ordinary", None))

    def test_reject_other_load_experiments(self):
        for flag in ("-GroundImmediate", "-GroundAudit", "-GroundVerify", "-ChannelNodes", "-CreekFlowAudit"):
            with self.assertRaises(ValueError):
                replays.control("UE "+flag, "stock")
        with self.assertRaises(ValueError):
            replays.verify(LOG+"GENESIS_GROUND_COST", "verify")

    def test_reject_mixed_missing_or_failed(self):
        for arm in (None, "stock", "terms"):
            with self.assertRaises(ValueError):
                replays.verify(LOG, arm)
        for bad in (LOG+STAMP, (STAMP+BED+FLOW)*3+JOIN, LOG.replace(STAMP, "", 1), LOG.replace("8456", "100", 1),
                    LOG.replace("mismatches=0", "mismatches=1"), LOG.replace("reverse=301", "reverse=309"),
                    LOG.replace("verify=1", "verify=0", 1), LOG.replace("40.81", "0.00"),
                    LOG.replace(BED+FLOW, FLOW+BED), LOG.replace(FLOW, "", 1)+FLOW,
                    LOG.replace("count=151", "count=150"), LOG+"GENESIS_REACH FAIL\n"):
            with self.assertRaises(ValueError):
                replays.verify(bad, "verify")


if __name__ == "__main__":
    unittest.main()

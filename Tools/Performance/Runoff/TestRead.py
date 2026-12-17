import json
import unittest

from . import Read as r


def storage(arm):
    page = arm in ("verify", "pages")
    has_map = arm != "pages"
    return (f"GENESIS_RILL_INDEX arm={r.ARMS.index(arm)} nodes=68465 before=0 "
            f"map={3000000 if has_map else 0} capacity={70000 if has_map else 0} compact=0 "
            f"pages={1195 if page else 0} entries={2247 if page else 0} stride=1040 "
            f"payload={1247294 if page else 0} allocated={1250000 if page else 0} "
            f"checked={68465 if arm == 'verify' else 0}")


def capture(arm):
    marker = "" if arm == "baseline" else " -RillIndex"+arm.title()
    lines = ["LogInit: ExecutableName: UnrealEditor.exe", "LogInit: Build Configuration: Development",
             "LogInit: Engine Version: 5.9.0-61469031+test",
             "LogInit: Command Line: -unattended -companiontest -creekpair -pairaudit -pairedface "
             "-expectbalanced -rainaudit -private=REDACT"+marker]
    for i in range(3):
        p = f"[2026.12.17-11.00.01:020][{i}]"
        if i:
            lines.append(p+f"LogWorld: Bringing World /Test/UEDPIE_{i-1}_L_Windward.L_Windward up for play now")
        if arm != "baseline":
            lines.append(p+storage(arm))
        lines.extend([
            p+"GENESIS_BED_LAYOUT planned=1 patches=263 nodes=68465 fans=132 indices=802788 scratch_bytes=68689",
            p+"GENESIS_SHINGLE count=1507",
            p+"GENESIS_CREEK length_m=219.20 vertices=68465 tris=21505 reverse=301 ms=50.00",
            p+"GENESIS_ISLAND digest=6670f321 vertices=66049 sample_ms=65.00 collision_ms=40.50 total_ms=260.00"])
    lines.extend(p+v for v in ("GENESIS_SWASH_PAIR PASS wet=27 dry=21", "GENESIS_CREEK_PAIR PASS nodes=152 midpoints=133",
                             "GENESIS_PAIR joined host=2 peer=2 local=True remote=True ok",
                             "Capture started. CSV ID: "+"a"*32, "GENESIS_RUNOFF_PAIR PASS",
                             "GENESIS_PAIR PASS local listen server and remote client", "Capture Ended. Writing CSV",
                             "LogExit: Exiting.", "Log file closed, today"))
    return "\n".join(lines)


class Receipts(unittest.TestCase):
    def test_separate_modes_and_private_output(self):
        for arm in r.ARMS:
            log = capture(arm)
            out = r.parse(log, arm)
            self.assertEqual(out["recipe"], 4)
            self.assertEqual(r.parse(log.replace("6670f321", "65c76b9b"), arm)["recipe"], 3)
            for role in out["roles"].values():
                self.assertEqual(role["creek_ms"], None if arm == "verify" else 50.)
                self.assertEqual(role["storage"] is None, arm == "baseline")
            for private in ("REDACT", "6670f321", "a"*32):
                self.assertNotIn(private, json.dumps(out))
            for other in r.ARMS:
                if arm != other:
                    with self.assertRaises(ValueError):
                        r.parse(log, other)

    def test_reject_mixed_changing_or_unclosed(self):
        log = capture("pages")
        for old, new in (("-RillIndexPages", "-RillIndexPages=0"), ("-rainaudit", "-rainaudit -RillIndexPages"),
                         ("-rainaudit", "-rainaudit -CreekFlowPair"), ("pages=1195", "pages=1194"),
                         ("-rainaudit", "-rainaudit -CreekLensPair"), ("LogExit:", "GENESIS_LENS PASS LogExit:"),
                         ("arm=4", "arm=3"), ("map=0", "map=200"), ("entries=2247", "entries=2290"),
                         ("allocated=1250000", "allocated=2000000"), ("allocated=1250000", "allocated=1"),
                         ("6670f321", "65c76b9b"), ("planned=1", "planned=0"), ("GENESIS_RILL_INDEX", "LOST"),
                         ("[0]GENESIS_BED", "[1]GENESIS_BED"), ("PASS wet=27", "PASS wet=26"),
                         ("UEDPIE_1", "UEDPIE_0"), ("Log file closed", "LOST"),
                         ("LogExit:", "GENESIS_RILL_INDEX FALLBACK LogExit:")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                r.parse(log.replace(old, new, 1), "pages")

    def test_mirror_must_cover_every_payload(self):
        log = capture("verify")
        for row in (log.replace("checked=68465", "checked=68464"), log.replace("capacity=70000", "capacity=0"),
                    log.replace("map=3000000", "map=0"), log+"\nGENESIS_RILL_INDEX QUERY_MISMATCH"):
            with self.assertRaises(ValueError):
                r.parse(row, "verify")

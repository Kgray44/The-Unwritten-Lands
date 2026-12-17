"""Closed, ordered 049 staging fixtures. No engine, files or gameplay."""
import json
import unittest

from . import Ground as g, Staging
from .TestGround import build, end, event, header, pair, smoke


def current(frame, total, preview, stage, mode):
    layout = event(frame, g.LAYOUT)
    base = build(frame, total).replace("1517", "1507").replace("reverse=309", "reverse=301")
    state = -1 if preview else 3
    if mode == "verify":
        probe = f"GENESIS_GROUND_CHECK stage={stage} ground={'ab'*20} sea={'cd'*20} body={state}"
    else:
        setup, registered = ("0.0000", -1) if preview else ("2.0000", 1)
        probe = (f"GENESIS_GROUND_COST stage={stage} hash_ms={setup} register_ms={setup} "
                 f"section_ms=7.0000 soil_ms=0.1000 body_registered={registered} body_section={state} "
                 f"bytes_section={200-10*stage} bytes_ocean={400-200*stage} bytes_populate={400-340*stage} "
                 f"scope_ms={total}.0001")
    return layout+base+event(frame, probe)


def fingerprint(stage, mode, day):
    command = ("-meadowaudit -unattended -nosound "+g.BED_FLAGS.replace("-coastshots", "-CoastShots")+
               ' -ExecCmds="py CreekReview.py" -Ground'+mode.title()+("" if stage else " -GroundImmediate"))
    command = command.replace("-glintsaved", "-GlintSaved")
    hdr = header(False).split("LogInit: Command Line: ")[0]+"LogInit: Command Line: "+command+"\n"
    return (hdr+event(0, 'Cmd: MAP LOAD FILE="private/L_Windward.umap"') +
            current(0, 117, True, stage, mode) +
            event(1, "LogWorld: Bringing World /Game/UEDPIE_0_L_Windward.L_Windward up for play private") +
            current(1, 211+stage, False, stage, mode) +
            event(1, "GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_1 role=3") +
            event(62, "GENESIS_RILL recipe (1166, 512.0, 84.0, 3)") +
            event(62, "GENESIS_RILL reverse=92 width_cm=140..550") +
            event(62, "GENESIS_BED digest="+"ef"*32) +
            event(62, "GENESIS_CHANNEL digest="+"01"*32) +
            event(62, "GENESIS_BED PASS")+end()).replace("2026.12.17", f"2026.12.{day:02}")


def parse(text, mode):
    return g.parse(text, mode=mode, current=True, bed=True)


def load(stage, mode, day):
    return parse(fingerprint(stage, mode, day), mode)


class StagingTests(unittest.TestCase):
    def setUp(self):
        self.verify = [load(0, "verify", 1), load(1, "verify", 2)]

    def test_sort_pair_and_sanitize(self):
        audits = [load(i, "audit", n) for n, i in enumerate((1, 0, 0, 1), 3)]
        result = Staging.compare(self.verify, audits[::-1])
        self.assertEqual(result["chronological_order"], ["staged", "immediate", "immediate", "staged"])
        world = result["worlds"]["pie_solo"]
        self.assertEqual(world["selected_array_bytes"]["bytes_ocean"]["staged_minus_immediate"], [-200]*2)
        self.assertEqual(world["diagnostic_ms"]["scope_ms"]["staged_minus_immediate"], [1.]*2)
        self.assertEqual(world["state_codes"], [[1, 3]]*4)
        self.assertFalse(result["speedup_verified"])
        self.assertIsNone(result["walkable_floor"])
        for key in ("private", "1166", "ab"*20, "ef"*32, "01"*32, "2026", "BP_"):
            self.assertNotIn(key, json.dumps(result))
        self.assertEqual(Staging.compare(self.verify, [])["worlds"], {})

    def test_missing_reused_and_mismatched(self):
        a, b = load(0, "audit", 3), load(1, "audit", 4)
        for items in ([a], [a, a], [b, b], [a, load(0, "audit", 4)],
                      [a, dict(b, channel="wrong")], self.verify):
            with self.assertRaises(ValueError):
                Staging.compare(self.verify, items)
        self.verify[0]["roles"]["preview"]["sea"] = "different"
        with self.assertRaises(ValueError):
            Staging.compare(self.verify, [a, b])

    def test_reject_mixed_commands_bad_probe_or_shots(self):
        sample = fingerprint(0, "audit", 3)
        for old, new in (("GroundImmediate", "GroundStage"), ("GroundAudit", "GroundVerify"),
                         ("-GlintSaved", "-GlintSaved -ReachTerms"), ("-CoastShots", "-CoastShots -FaceShots"),
                         ("-fps=30", "-fps=60"), ("RILL recipe", "RILL other"),
                         ("width_cm=140..550", "width_cm=140..540"), ("scope_ms=211", "scope_ms=101"),
                         ("body_section=3", "body_section=1"), ("bytes_section=200", "bytes_section=0"),
                         ("section_ms=7", "section_ms=9"),
                         ("BED PASS", "BED PASS\nLogScreenshot: saved"), ("BED PASS", "BED PASS\nGENESIS_X FAIL"),
                         ("stage=0", "stage=1"), ("301", "309"), ("[  1]GENESIS_GROUND", "[  2]GENESIS_GROUND"),
                         ("[ 62]GENESIS_CHANNEL", "[ 63]GENESIS_CHANNEL")):
            self.assertIn(old, sample)
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse(sample.replace(old, new, 1), "audit")
        with self.assertRaises(ValueError):
            g.parse(sample)
        with self.assertRaises(ValueError):
            parse(fingerprint(0, "verify", 3), "audit")

    def test_reference_version_and_saved_material(self):
        def v4(stage, day):
            return (fingerprint(stage, "verify", day).replace("65c76b9b", "6670f321")
                    .replace("84.0, 3)", "84.0, 4)").replace("-GlintSaved", "-StormGlintSaved"))
        runs = [parse(v4(i, 3+i), "verify") for i in (0, 1)]
        result = Staging.compare(runs, [])
        self.assertIn("v4", result["route"])
        self.assertEqual(result["material"], "Storm")
        for first in (self.verify[0], dict(runs[0], material="Glints")):
            with self.assertRaises(ValueError):
                Staging.compare([first, runs[1]], [])
        valid = v4(1, 3)
        for token in ("-GlintSaved", "-StormGlintSaved -GlintSaved", "-stormglintsaved", ""):
            with self.assertRaises(ValueError):
                parse(valid.replace("-StormGlintSaved", token), "verify")
        for text in (valid.replace("84.0, 4)", "84.0, 3)"), valid.replace("6670f321", "65c76b9b", 1)):
            with self.assertRaises(ValueError):
                parse(text, "verify")

    def test_ordinary_pair_and_packaged_are_distinct(self):
        # Ordinary editor runs have the layout marker, packaged Smoke does not.
        original = pair().replace("1517", "1507").replace("reverse=309", "reverse=301")
        for frame in (0, 1, 7):
            tag = event(frame, "LogTemp: Display: GENESIS_SHINGLE count=1507")
            original = original.replace(tag, event(frame, g.LAYOUT)+tag)
        game = smoke("").replace("1517", "1507").replace("reverse=309", "reverse=301")
        pair_report, smoke_report = [g.parse(log, current=True) for log in (original, game)]
        self.assertEqual(len(g.compare(pair_report, smoke_report)["roles"]), 4)
        v4_pair, v4_smoke = [g.parse(s.replace("65c76b9b", "6670f321"), current=True) for s in (original, game)]
        self.assertEqual(g.compare(v4_pair, v4_smoke)["recipe"], 4)
        with self.assertRaises(ValueError):
            g.compare(pair_report, v4_smoke)
        for flag in ("-CreekLensPair", "-RillIndexStock", "-ReachImmediate", "-GlintControl", "-PipelineAudit"):
            with self.assertRaises(ValueError):
                g.parse(original.replace("-pairaudit", "-pairaudit "+flag), current=True)
        for bad in (original.replace(event(1, g.LAYOUT), ""), game.replace("301", "309"),
                    original.replace("-pairaudit", "-pairaudit -GroundImmediate")):
            with self.assertRaises(ValueError):
                g.parse(bad, current=True)


if __name__ == "__main__":
    unittest.main()

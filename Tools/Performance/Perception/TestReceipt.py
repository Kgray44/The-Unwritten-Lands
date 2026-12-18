"""Synthetic O11 test vectors. Nothing here constitutes a captured view."""
import io
import json
import subprocess
import unittest
from unittest.mock import Mock

from . import ObserverPatch as patch, Receipt
from ..Atmosphere import Opening
from ..Observatory.TestViewEvidence import fixture
from ..Qualification.TestDrainage import section
from ..Qualification.TestWren import installations


HOST = ("GENESIS_PERCEPTION role=host n=4 empty=1 components=9 instances=87 "
        "potential=3 outside=3 unknown=3 total_us=26.000000 max_us=8.000000")
PEER = HOST.replace("host", "peer")
COMMAND = Opening.WREN_FLAGS.replace("PORT", "6411")+" -SettlePair -ViewAudit -PerceptionAudit"
IDENTITY = "GENESIS_OBSERVER_WORLD role=host recipe=7 digest=84a44bd3"


def windward():
    """Synthetic future pair. Bank counts illustrate bounds, not observed v7 counts."""
    layout, creek, trace, reach, island = section("outlet")
    build = [
        "GENESIS_ROCK_FLOW candidates=1 rate=0.22997",
        "GENESIS_DISCHARGE rate_m3_s=0.22997 sections=685 fit_ms=2.0000",
        layout, "GENESIS_SHINGLE count=1784", creek.replace("reverse=363", "reverse=368"),
        trace.replace("version=5", "version=7"), reach,
        "GENESIS_SEA vertices=83339 triangles=165652 depth_m=5.00 build_ms=9.00",
        "GENESIS_GROVE SM_FirNanite count=7666 placement_ms=3.00 register_ms=9.00",
        "GENESIS_STONES count=3000 vertices=74 tiles=1810 radius_cm=490.1",
        "GENESIS_GROVE SM_BoulderFit count=3000 placement_ms=7.00 register_ms=2.00",
        island.replace("84252641", "84a44bd3")]
    lines = ["LogInit: Command Line: "+COMMAND, "GENESIS_PAIR_BALANCED settings=[2, 2, 2, 2, 2]"]
    for tick in (0, 1, 7):
        lines.extend(f"[2026.12.17-00.00.00:123][  {tick}]LogTemp: Display: "+line for line in build)
    lines += [installations().removesuffix("GENESIS_PAIR joined "),
              "GENESIS_SWASH_PAIR PASS wet=27 dry=21",
              "GENESIS_CREEK_PAIR PASS nodes=151 midpoints=132",
              "GENESIS_BANK_PAIR PASS wet=1800 reverse=9 dry=2952",
              "GENESIS_PAIR joined host=2 peer=2 local=True remote=True terrain=IslandGround "
              "grove=[('SM_BoulderFit', 1784), ('SM_BoulderFit', 3000), ('SM_FirNanite', 7666)]",
              "GENESIS_PAIR settled callbacks=2"]
    uid = "a"*32
    view = fixture()[0].replace("private", uid).splitlines()
    lines += view[:2]+["GENESIS_MEADOW eye=-325/0 tiles=48 batches=48 patches=3952 lod_scale=0.70",
                       "GENESIS_PAIR_MEADOW host=48 peer=54 shared=38",
                       "GENESIS_PAIR server_cm=950.0 discrepancy_cm=2.0 host_gap_cm=300.0 peer_gap_cm=70.0"]
    events = [[] for _ in range(14)]
    frames = [(0, 0)]+[(3, 2)]*4+[(6, 4.8)]*4+[(9, 7.8)]*2+[(13, 12)]
    for (frame, seconds), key in zip(frames, Opening.CMD, strict=True):
        lines.append(f'CSVEvent "Cmd: {key}" [Frame {frame}]')
        events[frame].append(f"Cmd: {key}##{seconds}")
    lines += [view[4], IDENTITY, HOST, IDENTITY.replace("host", "peer"), PEER, *view[5:-1],
              "Capture Ended. Writing CSV"]
    for role, wet, spec in (("host", ".2000", ".19236"), ("peer", ".4000", ".17472")):
        lines += [f"GENESIS_FOAM_LENS view={role} runoff=0.6295 join=0.5000",
                  f"GENESIS_JET_LENS view={role} wet=0.6295 flow=0.27929 dry=0.22997",
                  f"GENESIS_LENS view={role} time=1.000 eye=<private> field=0{wet} material=0{wet} "
                  f"expected_specular=0{spec}"]
    lines += ["GENESIS_LENS PASS distinct local creek material inputs",
              "GENESIS_PAIR PASS local listen server and remote client",
              "GENESIS_PAIR_RESTORE original=[3, 3, 3, 3, 3] restored=[3, 3, 3, 3, 3]", view[-1]]
    header = "EVENTS,FrameTime,ULViewOrdinal"
    csv = [header]+[";".join(cell)+",17,"+str(i) for i, cell in enumerate(events, 1)]
    csv += [header, f"[HasHeaderRowAtEnd],1,[csvid],{uid},[csvmaxfilebytesreached],0,[commandline],{COMMAND}"]
    return "\n".join(lines), "\n".join(csv)


def memory(text):
    path = Mock()
    path.stat.return_value.st_size = len(text)
    path.open.return_value = io.StringIO(text)
    path.read_text.return_value = text
    return path


class Observer(unittest.TestCase):
    def test_windward_v7_pair_only(self):
        log, csv = windward()
        result = Receipt.read(memory(log), memory(csv), windward_v7=True)
        self.assertEqual(result["windward"], dict(recipe=7, builds_checked=3))
        self.assertNotIn("private", json.dumps(result))
        with self.assertRaises(ValueError):
            Receipt.read(memory(log), memory(csv))
        with self.assertRaises(ValueError):
            Receipt.read(memory(log), memory(csv), False, windward_v7=True)
        with self.assertRaises(ValueError):
            Receipt.read(memory(log), memory(csv.replace("a"*32, "b"*32)), windward_v7=True)
        for old, new in ((IDENTITY, ""), (IDENTITY, IDENTITY+"\n"+IDENTITY),
                         (IDENTITY, IDENTITY.replace("host", "peer")), ("recipe=7", "recipe=5"),
                         ("version=7", "version=5"), ("reverse=368", "reverse=367"),
                         ("count=7666", "count=7357"), ("count=3000", "count=3128"),
                         ("84a44bd3", "84252641"), ("[  7]", "[  8]"), ("mismatches=0", "mismatches=1"),
                         ("GENESIS_PAIR_MEADOW", "other"), ("wet=27 dry=21", "wet=27 dry=22"),
                         ("reverse=9 dry=2952", "reverse=9 dry=2999"), ("GENESIS_FOAM_LENS", "other"),
                         ("-PerceptionAudit", "-PerceptionAudit -FieldCamera")):
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                Receipt.read(memory(log.replace(old, new, 1)), memory(csv), windward_v7=True)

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

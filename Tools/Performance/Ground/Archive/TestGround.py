"""Synthetic fixtures for the Windward role and clock checks."""
import json
import unittest

from . import Ground as g


def event(frame, body):
    return f"[2026.12.17-01.02.03:000][{frame:3d}]{body}\n"


def build(frame, total):
    return "".join(event(frame, "LogTemp: Display: GENESIS_" + detail) for detail in (
        "SHINGLE count=1517",
        "CREEK length_m=219.20 vertices=68465 tris=21505 reverse=309 ms=44.00",
        "SEA vertices=81192 triangles=161358 depth_m=5.00 build_ms=10.00",
        "GROVE SM_FirNanite count=7342 placement_ms=3.00 register_ms=4.00",
        "GROVE SM_BoulderFit count=3128 placement_ms=2.00 register_ms=1.00",
        f"ISLAND digest=65c76b9b vertices=66049 sample_ms=70.00 collision_ms=8.00 total_ms={total}.00",
    ))


def header(smoke):
    binary, flags, cmd = ("UnwrittenLands", g.SMOKE_FLAGS, "Input.+key W") if smoke else (
        "UnrealEditor", g.PAIR_FLAGS, "py Companion.py")
    mounts = """LogPakFile: Display: Mounted IoStore container "private/Content/Paks/UnwrittenLands-Windows.utoc"
LogPakFile: Display: Mounted Pak file 'private/Content/Paks/UnwrittenLands-Windows.pak'
""" if smoke else ""
    return f"""Log file open, 12/17/26 01:02:00
{mounts}LogInit: ExecutableName: {binary}.exe
LogInit: Engine Version: 5.9.0-61469031
LogInit: Build Configuration: Development
LogInit: Command Line: -unattended -nosound -meadowaudit {flags} -ExecCmds="{cmd}"
"""


def floor(i, x):
    return event(i, f"LogCharacterMovement: VeryVerbose: [Role:3] FindFloor: BP_ThirdPersonCharacter_C_3 "
                    f"at location X={x}.000 Y=0.000 Z=1012.000")


def end():
    return event(241, "LogExit: Exiting.") + event(241, "Log file closed, 12/17/26 01:02:04")


def smoke(extra):
    return (header(True) + event(0, "LogLoad: LoadMap: " + g.MAP) +
            event(0, "LogWorld: Bringing World " + g.MAP + ".L_Windward up for play private") +
            build(0, 744) + event(0, "GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_3 role=3") +
            floor(0, 0) + event(0, "LogLoad: Took 0.80 seconds to LoadMap(" + g.MAP + ")") +
            event(0, "LogLoad: (Engine Initialization) Total time: 4.51 seconds") +
            "".join(floor(i, i) for i in range(1, 240)) +
            event(240, "LogCore: Engine exit requested (reason: Win RequestExit)") + extra +
            event(241, "LogCore: Engine exit requested (reason: EngineExit() was called)") + end())


def pair():
    return (header(False) + event(0, 'Cmd: MAP LOAD FILE="private/L_Windward.umap"') + build(0, 117) +
            event(1, "LogWorld: Bringing World /Game/UEDPIE_0_L_Windward.L_Windward up for play private") +
            event(1, "IpNetDriver listening on port 123") + build(1, 207) +
            event(5, "LogWorld: Bringing World /Game/UEDPIE_1_L_Windward.L_Windward up for play private") +
            event(6, "LogNet: Join succeeded: private") + build(7, 221) +
            event(9, "GENESIS_PAIR_BALANCED settings=[2, 2, 2, 2, 2]") +
            event(9, "GENESIS_SWASH_PAIR PASS wet=27 dry=21") +
            event(9, "GENESIS_CREEK_PAIR PASS nodes=152 midpoints=133") +
            event(9, "GENESIS_PAIR joined host=2 peer=2 local=True remote=True elapsed_s=2.35 "
                     "terrain=IslandGround grove=[('SM_BoulderFit', 1517), ('SM_BoulderFit', 3128), "
                     "('SM_FirNanite', 7342)]") +
            event(10, "Capture started. CSV ID: " + "a"*32) +
            event(220, "GENESIS_RUNOFF_PAIR PASS depth_cm=17.097") +
            event(220, "GENESIS_PAIR PASS local listen server and remote client") +
            event(221, "GENESIS_PAIR_RESTORE original=[3, 3, 3, 3, 3] restored=[3, 3, 3, 3, 3]") +
            event(221, "Capture Ended. Writing CSV to file : private") + end())


class Tests(unittest.TestCase):
    def test_roles_nested_and_sanitized(self):
        result = g.compare(g.parse(pair()), g.parse(smoke(floor(240, 240))))
        self.assertEqual({k: v["island_total_ms"] for k, v in result["roles"].items()},
                         dict(preview=117, pie_host=207, pie_peer=221, packaged_development=744))
        self.assertEqual(result["roles"]["pie_host"]["combined_ground_ms"], 78)
        for secret in ("private", "65c76b9b", "a"*32, "BP_", "2026", "SM_Fir"):
            self.assertNotIn(secret, json.dumps(result))

    def test_final_probe_never_finishes_movement(self):
        self.assertEqual(g.parse(smoke("")), g.parse(smoke(floor(240, 999))))
        for extra in (floor(241, 240), floor(240, 999)*2):
            with self.assertRaises(ValueError):
                g.parse(smoke(extra))
        with self.assertRaises(ValueError):
            g.parse(smoke(floor(240, 999)).replace(floor(239, 239), floor(239, 10)))

    def test_repeated_frame_labels_and_truncated_motion(self):
        text = smoke("")
        g.parse(text.replace(floor(28, 28), floor(29, 28)))
        with self.assertRaises(ValueError):
            g.parse(text.replace(floor(28, 28), ""))

    def test_bad_logs(self):
        for text, substitutions in (
            (pair(), (("UEDPIE_1", "UEDPIE_0"), ("-unattended", "-unattended -CoastShots"),
                      ("[  7]LogTemp", "[  6]LogTemp"), ("host=2", "host=1"), ("PASS local", "FAIL local"),
                      ("ms=44.00", "ms=91.00"), ("total_ms=117", "total_ms=97"))),
            (smoke(""), (("UnwrittenLands.exe", "UnrealEditor.exe"), ("Development", "Shipping"),
                         ("-benchmark", "-game"), ("Mounted IoStore", "Missing"), ("Mounted Pak", "Missing"),
                         ("X=0.000", "X=nan"), ("role=3", "role=2"), ("65c76b9b", "00000000"),
                         ("68465", "68466"), ("LoadMap:", "Other:"), ("LogExit: Exiting.", "Early")))):
            for before, after in substitutions:
                with self.subTest(before=before), self.assertRaises(ValueError):
                    g.parse(text.replace(before, after, 1))

    def test_reject_oversize_truncation_and_multiple_runs(self):
        for text in ("a"*(g.LIMIT + 1), pair()[:-14], smoke("") + "extra", pair() + pair()):
            with self.assertRaises(ValueError):
                g.parse(text)

    def test_exclude_probes_from_stock(self):
        for switch in ("-GroundLayout", "-GroundStage", "-GroundAudit=1", "-GroundVerify", "-ChannelNodes"):
            with self.subTest(switch=switch), self.assertRaises(ValueError):
                g.parse(pair().replace("-unattended", "-unattended " + switch))
        with self.assertRaises(ValueError):
            g.parse(smoke("").replace("LogExit: Exiting.", "GENESIS_GROUND_COST mode=1\nLogExit: Exiting."))

    def test_separate_roles_and_shingle_groups(self):
        editor = g.parse(pair())
        for other in (editor, g.parse(smoke("").replace("1517", "1525"))):
            with self.assertRaises(ValueError):
                g.compare(editor, other)


if __name__ == "__main__":
    unittest.main()

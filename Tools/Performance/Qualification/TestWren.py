import unittest
from . import Capture, Drainage, LensEvidence, Pair
from .TestDrainage import section
from ..Atmosphere import Opening


def installations():
    lines = []
    for i, role in enumerate((3, 1, 3, 2)):
        lines += [f"GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_{i//2} role={role}",
                  f"GENESIS_OUTFIT Wren Ridge Welt role={role}"]
    return "\n".join(lines+["GENESIS_PAIR joined "])


class Wren(unittest.TestCase):
    def test_outfit_and_role_sequence(self):
        text = installations()
        self.assertEqual(Pair.outfit(text, True)["local_roles"], [3, 1, 3, 2])
        with self.assertRaises(ValueError):
            Pair.outfit(text, False)
        for bad in (text.replace("Ridge", "Mixed", 1), text.replace("role=2", "role=1"),
                    text.replace("C_1", "C_0"), text+"\nGENESIS_OUTFIT Wren Ridge Welt role=2"):
            with self.assertRaises(ValueError):
                Pair.outfit(bad, True)

    def test_commands(self):
        flags = Opening.WREN_FLAGS.replace("PORT", "6721")
        Opening.wren_control(flags)
        Opening.wren_control('Game.uproject" '+flags+'"')
        for flag in ("-HardRainJoin", "-ClassicWalker", "-RingSweep", "-HideWaterBeads"):
            with self.assertRaises(ValueError):
                Opening.wren_control(flags+" "+flag)
            with self.assertRaises(ValueError):
                Capture.exclude_staging(flag)
        for line in (flags.replace("-RainAudit", ""), flags+" -NoSound", flags.replace("6721", "PORT")):
            with self.assertRaises(ValueError):
                Opening.wren_control(line)

    def test_rock_and_fit_are_a_pair(self):
        rock = "GENESIS_ROCK_FLOW candidates=1 rate=0.22997"
        fit = "GENESIS_DISCHARGE rate_m3_s=0.22997 sections=685 fit_ms=2.0000"
        tag = "[2026.12.17-00.00.00:123][  1]LogTemp: Display: "
        text = "\n".join(tag+s for s in (rock, fit, *section("outlet"))).replace("reverse=363", "reverse=367")

        def read(value, wren=True):
            _, take = Drainage.sequence(value)
            return Drainage.build(take, "outlet", wren=wren)

        self.assertFalse(read(text)["verified_projections"])
        with self.assertRaises(ValueError):
            read(text, False)
        for a, b in ((rock, ""), ("candidates=1", "candidates=2"), ("0.22997", "0.23207"),
                     ("367", "363"), (tag+fit, tag.replace("  1]", "  2]")+fit)):
            with self.assertRaises(ValueError):
                read(text.replace(a, b, 1))

    def test_dry_rate_and_wet_flow(self):
        text = "\n".join(["Capture Ended. Writing CSV",
                          "GENESIS_JET_LENS view=host wet=0.6295 flow=0.27929 dry=0.22997",
                          "GENESIS_LENS view=host",
                          "GENESIS_JET_LENS view=peer wet=0.6271 flow=0.27910 dry=0.22997",
                          "GENESIS_LENS view=peer"])
        self.assertEqual(LensEvidence.runoff(text, outlet_saved=True, wren=True)["host"]["dry_m3_s"], .22997)
        with self.assertRaises(ValueError):
            LensEvidence.runoff(text, outlet_saved=True)
        for bad in (text.replace(".22997", ".23207", 1), text.replace(".27910", ".27916")):
            with self.assertRaises(ValueError):
                LensEvidence.runoff(bad, outlet_saved=True, wren=True)

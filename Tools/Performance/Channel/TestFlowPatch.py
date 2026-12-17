"""Tests of the source boundary, review variants and replay extraction."""
import unittest

from . import FlowPatch as flow, ReplaySource


class ChannelTests(unittest.TestCase):
    source = (flow.ROOT / flow.FILE).read_text(encoding="utf-8")

    def test_fail_closed(self):
        for bad in (self.source.replace("WaterUV.Emplace", "UV.Emplace", 1),
                    self.source.replace("if (Render && Boulder)", "if (Render && Stone)"),
                    self.source.replace("    UE_LOG(LogTemp,Display,TEXT(\"GENESIS_CREEK",
                                        "    Reuse(P);\n    UE_LOG(LogTemp,Display,TEXT(\"GENESIS_CREEK"),
                    flow.transform(self.source)):
            self.assertNotEqual(bad, self.source)
            with self.assertRaises(ValueError):
                flow.transform(bad)
        with self.assertRaises(ValueError):
            flow.generate(audit=True)

    def test_shingle_suffix_and_inclusion(self):
        anchor = "            Stones->RegisterComponent();"
        changed = self.source.replace(anchor, "            // newer wear override\n" + anchor)
        self.assertNotEqual(self.source, changed)
        for nodes in (True, False):
            trial = flow.transform(changed, nodes)
            self.assertIn("// newer wear override", trial)
            self.assertEqual(trial.count('#include "Misc/CommandLine.h"'), 1)
            self.assertEqual(trial.count('#include "Misc/Parse.h"'), 1)
            self.assertEqual(trial.count("PatchNodeIds;"), int(nodes))
            self.assertEqual(trial.count("PackFlow("), 1)
            self.assertIn("WaterNodeCount,Tri.Num()/3,Reverse,", trial)
            self.assertIn('TEXT("ChannelFlow")', trial)
            self.assertIn('GetNetMode()==NM_Standalone', trial)
            self.assertIn("GetWorld()->IsGameWorld()", trial)
            self.assertIn("M_CreekWake.M_CreekWake", trial)
            self.assertEqual(trial[trial.index("FCoastalWater AIsland::CreekAt"):],
                             self.source[self.source.index("FCoastalWater AIsland::CreekAt"):])

    def test_scope_and_alignment(self):
        full = flow.generate(nodes=True, audit=True, probe=True)
        checkpoints = ["Trial.Begin()", "auto Node=", "auto Face=", "Trial.Mark(Trial.Walk)",
                       "BedIndices=MoveTemp(", "Trial.Mark(Trial.Ground)", "PackFlow(",
                       "Trial.Mark(Trial.Remap)", "Tangent.Reserve", "Trial.Mark(Trial.Tangents)",
                       "Flow->RegisterComponent()", "Trial.Mark(Trial.Register)",
                       "Flow->CreateMeshSection_LinearColor", "Trial.Mark(Trial.Create)", "Trial.Report(",
                       "Flow->SetMaterial(", "if (Render && Boulder)"]
        order = [full.index(x) for x in checkpoints]
        self.assertEqual(sorted(order), order)
        for stream in ("P", "N", "WaterUV", "Color"):
            self.assertIn(f"{stream}[To]={stream}[From]", full)
            self.assertIn(f"{stream}.SetNum(Kept,EAllowShrinking::No)", full)
        self.assertNotIn("GENESIS_CHANNEL_COST", full)
        self.assertEqual(flow.generate(nodes=True, audit=True).count("+++ b/"), 1)

    def test_real_production_loops(self):
        replay = ReplaySource.generate()
        for original in ("Course.Vertex(", "BedIndices=MoveTemp(Stitched);",
                         "auto Face=", "Index.FindChecked(", "CreekNodes.Add("):
            self.assertEqual(replay.count(original), 2)
        self.assertEqual(replay.count("PackFlow("), 1)
        self.assertEqual(replay.count("PatchNodeIds[E]=Node("), 1)
        self.assertNotIn("NewObject", replay)
        self.assertNotIn("Trial.Report(", replay)


if __name__ == "__main__":
    unittest.main()

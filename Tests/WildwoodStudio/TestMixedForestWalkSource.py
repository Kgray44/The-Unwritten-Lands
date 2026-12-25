import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
class Source(unittest.TestCase):
 def test_route(self):
  s=(ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8").split('if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))||FParse::Param(Args,TEXT("StudioHanamiWalk")))',1)[1].split('if(FParse::Param(Args,TEXT("StudioCanopyTransect")))',1)[0]
  self.assertEqual(s.count("TeleportTo("),1);self.assertIn("Motion->ReadCurrent",s);self.assertIn("DryCorridor(",s)
  self.assertIn("SceneDepthWorldUnits",s);self.assertIn("Bearing==3?60.",s);self.assertIn("Walk<200.||Walk>300.",s)
  self.assertIn("GameKey(EKeys::W,true)",s);self.assertIn("post_commit_relocations=0",s)
 def test_planner(self):
  s=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioMixedForestWalk.h").read_text()
  self.assertIn("KnownEdges",s);self.assertIn("Component[start]",s);self.assertIn("LongestGeodesicM",s);self.assertIn("visited[k]",s);self.assertIn("PlanGrid<109,4>",s);self.assertIn("!oakNear(Location(a))",s);self.assertIn("Length>=200.",s)
 def test_actual_edge_diagnostics(self):
  w=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp").read_text(encoding="utf8").split("bool AIsland::StudioMixedWalkPlans",1)[1].split("bool AIsland::StudioMixedWalkWitness",1)[0]
  for gate in ("Safe(H,.32,1.2)", "H.WaterDepthM<=.001", "H.RockPotential<.70", ">.35", "{-.65,.65}", "Probe.HeelRadiusM=.75", "PhysicalConflict(Probe,Art)", "reject_dry=%u", "reject_height=%u", "reject_side=%u", "reject_obstacle=%u", "largest_component=%u"):
   self.assertIn(gate,w)
if __name__=="__main__":unittest.main()

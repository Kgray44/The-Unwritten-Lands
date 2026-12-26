from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
S=R/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def test_finite_source_grammar(self):
  p=(S/"HanamiBloomPockets.h").read_text(encoding="utf8")
  for t in ("InitialSeasonReserve", "MinSeparationM=.018","TileCap=4096,ResidentCap=9","ActualRegistered","HanamiFloor","SourceProjectedM2","std::hypot","Dry(h)"):
   self.assertIn(t,p)
 def test_native_ground_owner(self):
  p=(S/"StudioHanamiPetalGroundNative.h").read_text(encoding="utf8")
  for t in ("Async(EAsyncExecution::ThreadPool","Bloom::PlanPockets","SeatLocal(Surface","support.ImpactNormal.Z<.90","GetInstanceTransform","SetVisibility(false)","SetVisibility(true)","Contact.ReleaseGroups","FinishPlanning","STUDIO_HANAMI_BLOOM_POCKET_TILE"):
   self.assertIn(t,p)
  self.assertIn("HanamiPetals.Prune",(S/"StudioGroundLifeNative.h").read_text(encoding="utf8"))
  self.assertIn("CompleteBloomSeats",(S/"ForestArtNative.cpp").read_text(encoding="utf8"))
 def test_private_scope_and_parser(self):
  p=(S/"StudioRoute.h").read_text(encoding="utf8")
  for t in ("StudioHanamiBloomPockets=","-BloomPockets-","StudioHanamiPetalGroundTrial","DenseLitterScope","StudioHanamiYoshinoBCTrial","StudioHanamiAsyncStreamPacing"):
   self.assertIn(t,p)
  q=(R/"Tests/WildwoodStudio/HanamiCanonicalEyeEvidence.py").read_text(encoding="utf8")
  for t in ("bloom_pockets=None", "Unrequested bloom pocket fixture","petal_cap=4096 if bloom_pockets", "Actual finite source-projected pocket concentration"):
   self.assertIn(t,q)
if __name__=="__main__":unittest.main()

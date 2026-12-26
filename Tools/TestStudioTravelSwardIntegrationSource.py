from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"StudioSharedSwardNative.cpp").read_text()
W=(R/"StudioWorld.cpp").read_text()
I=(R/"StudioTravelGrassWorld.inl").read_text()
S=(R/"StudioHanamiPreview02Native.cpp").read_text()
class SharedTravel(unittest.TestCase):
 def test_named_opt_in_both_atlas(self):
  for t in ("SwardFollow-TravelGrass-control-r01","SwardFollow-TravelGrass-candidate-r01","TravelSwardReservation==SharedTravelCandidateNamed","==SharedTravelNamed","both_arms_same_atlas=1"):
   self.assertIn(t,S)
  self.assertIn("Run.SharedSward.Active()!=Run.TravelGrass.SharedReservation",W)
 def test_actual_staged_order(self):
  self.assertLess(I.index("Run.SharedSward.ReserveTravel"),I.index("FTravelGrassNative::Commit"))
  self.assertLess(I.index("FTravelGrassNative::Commit"),I.index("Run.SharedSward.CommitTravel"))
  self.assertIn("Run.SharedSward.AbortTravel(Op.Plan,!Base->TravelGrassSupplement)",I)
  self.assertIn("Run.SharedSward.ReleaseTravel(Op.Plan,Retired)",I)
  self.assertIn("Run.SharedSward.ReleaseTravel(RetirePlan,true)",W)
 def test_atlas_state_and_shared_stock(self):
  for t in ("S.Pending.Valid||S.Planned.IsValid()||S.RetiredTexture.Get()","GetInstanceTransform(Index,Actual,false)","!S.Receipts||!S.VisibleTexture.Get()","Bound!=S.VisibleTexture.Get()","HanamiTravelSwardReservation::Check","S.TravelLedger.Commit","S.TravelLedger.Release","S.AddTravelPlants(K,Plants)","S.SharedBroadTotal(ActualTriangles)","It->second+=Plan.Stock.NearTriangles","It->second-=Plan.Stock.NearTriangles","if(S.Planned.IsValid())S.PlanInvalid=true;if(S.Pending.Valid)S.PendingInvalid=true"):
   self.assertIn(t,C)
  self.assertNotIn("S.Invalidate(",C.split("bool FStudioSharedSward::CommitTravel",1)[1].split("void FStudioSharedSward::Advance",1)[0])
if __name__=="__main__":unittest.main()

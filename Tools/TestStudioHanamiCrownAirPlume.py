from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
H=(R/"HanamiDetachedPetalStudy.h").read_text()
N=(R/"StudioHanamiDetachedPetalsNative.cpp").read_text()
class Plume(unittest.TestCase):
 def test_actual_existing_sources(self):
  self.assertIn('PlumeRequested(){return FreshRequested()',N)
  self.assertIn('SourcePoint(Crown,Epoch,J)',N)
  self.assertIn('P::PlumeRange(At,Pure(Eye),ReadAir(At),Server)',N)
  a=H.split("inline double PlumeRange",1)[1].split("struct PlumeOpportunity",1)[0]
  for x in ("Current(A,Now)","Opportunity(A,Now)","A.Wind","Walker.Z","Pos-Walker"):self.assertIn(x,a)
  self.assertNotIn("Camera",a)
 def test_same_pool_same_actual_query_budget(self):
  self.assertIn("Allocation.Assigned!=Allocation.Original",N)
  self.assertIn("P::ApproachingNearby(Item.Position,Item.Velocity,Pure(Eye))",N)
  self.assertIn("S.Plume?P::PlumeWork",N)
  self.assertIn("FreshNearSlots",H)
  self.assertIn("same_pool=1 source_size_unchanged=1",N)
  self.assertIn("IndividualPetalScale",N)
 def test_no_change_actual_transport(self):
  self.assertIn("P::Step(Item,StepAir,Server,StepDt,Floor,Contact.Valid)",N)
  self.assertIn("predicted_priority_only=1 camera_emitter=0 actual_raster_pending=1",N)
  self.assertIn("if(!Loan)return ReallocateFreshCurtain",H)
  self.assertIn("if(!TargetCount)return ReallocateFreshCurtain",H)
if __name__=="__main__":unittest.main()

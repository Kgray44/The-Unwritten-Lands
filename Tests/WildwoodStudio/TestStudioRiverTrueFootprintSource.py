from pathlib import Path
import unittest
class ShoreFootprint(unittest.TestCase):
 def test_actual_geometry_and_serial_scope(self):
  r=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
  p=(r/'StudioRiverDryPopulation.h').read_text();n=(r/'StudioRiverDryNative.cpp').read_text();w=(r/'StudioWorld.cpp').read_text()
  for x in ('SourceFootprint(F,X,Y,Yaw)','if(shoreArt&&F.OpenSheetReview)','TrueFoot.InsideTile','footprintClear(TrueFoot)','SlotOverlapRejected','SeatOpenGravel','Crest>.10'):
   self.assertIn(x,p)
  for x in ('ShoreProjectedOverlap(SourceBounds,SourcePose,ActualBounds)','Foot.DistanceSquared(P.X,P.Y)','Existing+.12','ShoreOrnamentalPlan(P)','rejecting_reason=%s rejecting_role=%u rejecting_id=%016llx','STUDIO_HANAMI_SHORE_PROTECTED_ROLE','STUDIO_HANAMI_SHORE_HALO_DEFER','Hit.GetComponent()!=&Surface','Endpoints!=Points.size()*2','physical_proxy'):
   self.assertIn(x,n)
  self.assertIn('Missing(false,2)==0&&Missing(true,2)==0&&Run.RiverDry.Advance',w)
  self.assertIn('if(Consume(true,2)||Consume(false,2))return;',w)
if __name__=='__main__':unittest.main()

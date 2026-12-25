from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class GapSurveyContract(unittest.TestCase):
 def test_scope(self):
  route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text();self.assertIn('WayfinderTest-Studio-Coverage-PveGapSurvey-',route);self.assertIn('if(PveGapSurveyRequested())return false;',route);self.assertIn('no integrated pilot placement witness authorized yet',route)
 def test_actual_halo_and_nonadmission(self):
  src=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text().split('bool AIsland::StudioPveGapSurvey(')[1].split('bool AIsland::StudioShrubRootSeat(')[0]
  for token in ('GetInstanceTransform','IsRegistered','SeatedItems.Num()','LineTraceSingleByChannel','Hit.GetComponent()!=Surface','OverlapBlockingTestByChannel','route_clearance_proven=0','collision_qualified=0','placement=0','Checked==25'):self.assertIn(token,src)
  for token in ('NewObject<','RegisterComponent','Admit(','AddInstance','LoadObject'):self.assertNotIn(token,src)
 def test_closed_profile_hold(self):
  src=(ROOT/'Source/UnwrittenLands/WildwoodStudio/PveCompoundTrunk.h').read_text();self.assertIn('ClosedActual',src);self.assertIn('GroundAndTopCapsProven=false',src);self.assertIn('CollisionQualified=false',src);self.assertIn('q.MinRadius-q.Uncertainty-MarginM',src)
if __name__=='__main__':unittest.main()

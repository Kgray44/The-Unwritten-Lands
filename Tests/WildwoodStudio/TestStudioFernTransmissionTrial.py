import unittest
from pathlib import Path
r=Path(__file__).resolve().parents[2];w=r/'Source/UnwrittenLands/WildwoodStudio';h=(w/'StudioSSSTrial.h').read_text();ui=(r/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();world=(w/'StudioWorld.cpp').read_text()
class FernTrial(unittest.TestCase):
 def test_private_scope_no_grass_change(self):
  for s in ('StudioFernTransmissionTrial','StudioFernTransmissionMotion','WayfinderTest-Studio-Coverage-FernTransmission-','FernTransmissionAdmission.txt','b9bbb78b0ddce495978d5249e6c992f5ee2ae52040b542f5d6824706604e3017','cf413489e42c5ff73cf1290ab960b8dc0155e472b0dd1d47257afdb0a4ef75b3','NM_Standalone','StudioSeatWitness'):self.assertIn(s,h)
  self.assertIn('A==Arm::FernPositive&&!Grass',h);self.assertIn('M_FernPositive',h)
  self.assertIn('if(FernMotion) return Arm::Invalid',h)
  self.assertIn('StudioFernTransmissionTrial',(w/'StudioRoute.h').read_text())
 def test_real_registered_tile_ledger(self):
  for s in ('STUDIO_FERN_TRANSMISSION_TILE','Tile->SeatedItems','GetInstanceTransform','GroundContactRooted','bEvaluateWorldPositionOffset','GetMaxWorldPositionOffsetDisplacement','SSSTrial::ObjectPath','FernExpectedCount','GrassExpectedCount'):self.assertIn(s,world)
 def test_actual_motion_hold_and_exact_target(self):
  for s in ('FernMotion?1:','FernMotion?3:','(GroundTransmission||FernMotion)&&T.Role==4','STUDIO_FERN_TRANSMISSION_MOTION_COMPLETE','FernMotionPendingShot','FernMotionRequestFrame','ActualBytes!=FernMotionPendingBytes','SelectedNative(true)'):self.assertIn(s,ui)
  a=ui.index('if(!FernMotionPendingShot.IsEmpty())');b=ui.index('if(!TransmissionPendingShot.IsEmpty())',a);self.assertLess(ui[a:b].index('STUDIO_FERN_TRANSMISSION_MOTION_COMPLETE'),ui[a:b].index('RestoreMotionWind()'))
if __name__=='__main__':unittest.main()

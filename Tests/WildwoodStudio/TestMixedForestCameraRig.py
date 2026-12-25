import math,unittest
from pathlib import Path
from MixedForestWalkEvidence import rig_pivot,RIG_PIVOT_TOL_CM
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class CameraRig(unittest.TestCase):
 def test_actual_source_contract(self):
  gear=(R/'Character/ExplorerGear.h').read_text();cam=(R/'Camera/FreeGazeCamera.cpp').read_text();self.assertIn('EyeLead = 30.f',gear);self.assertIn('FRotator(0.,Aim.Yaw,0.).Vector()',cam);self.assertIn('Here + FVector::UpVector*EyeZ + Forward*Reach',cam);self.assertLess(RIG_PIVOT_TOL_CM,8.)
 def test_opposite_bearing_physical_pivot(self):
  station={'xy':'2,3'};p=(200.,300.,900.)
  for pitch,yaw in ((0.,0.),(0.,180.),(0.,90.),(60.,0.),(0.,-135.)):
   angle=math.radians(yaw);eye=(p[0]+30*math.cos(angle),p[1]+30*math.sin(angle),p[2]);shot={'eye_cm':','.join(map(str,eye)),'aim':f'{pitch},{yaw},0'};actual,error=rig_pivot(shot,station);self.assertLess(math.dist(actual,p),1e-8);self.assertLess(error,1e-8)
 def test_reject_actual_wrong_lead_or_pawn(self):
  for x in (200.,229.5,231.,260.):
   with self.assertRaises(ValueError):rig_pivot({'eye_cm':f'{x},300,900','aim':'0,0,0'},{'xy':'2,3'})
if __name__=='__main__':unittest.main()

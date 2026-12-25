import unittest
from pathlib import Path
from HanamiWalkEvidence import rig_pivot
class CameraRig(unittest.TestCase):
 def test_yaw_relative_exact_native_reach(self):
  station={"xy":"1,2"}
  for aim,eye in (("0,0,0","130,200,170"),("0,90,0","100,230,170"),("0,180,0","70,200,170"),("-58,-90,0","100,170,170")):
   pivot,error=rig_pivot({"eye_cm":eye,"aim":aim},station)
   self.assertLessEqual(error,.25);self.assertAlmostEqual(pivot[0],100);self.assertAlmostEqual(pivot[1],200)
  with self.assertRaises(ValueError):rig_pivot({"eye_cm":"131,200,170","aim":"0,0,0"},station)
 def test_preserve_raw_primary_depth_matching(self):
  s=(Path(__file__).parent/"HanamiWalkEvidence.py").read_text(encoding="utf8")
  self.assertIn("inspect_primary(p,depth_rows[k],shots[k])",s)
  self.assertIn("matched_eye<=.25",s)
  self.assertIn("drift<=RIG_PIVOT_TOL_CM",s)
  self.assertIn("camera_model[i]=model",s)
if __name__=="__main__":unittest.main()

import unittest,math
from HanamiCanonicalEyeEvidence import canonical_pose,canonical_anchor
class Canonical(unittest.TestCase):
 def setUp(self):
  self.a=dict(station="1",leg="1",nominal="1,2",actual_pawn="1.03,2",seat_cm="100,200,5112",floor_cm="5000",pivot_cm="100,200,5154",half_cm="90",base_eye_cm="64",lead_cm="30",fov="90",source_collision="1",actual_ground="1",diagnostic_camera="1",water="0",pawn_relocated="0")
  self.s=dict(eye_cm="130,200,5154",aim="0,0,0",first_person="0",diagnostic_eye="1")
 def test_nominal_not_actual_player_settle(self):
  self.assertTrue(canonical_anchor(self.a,(1.,2.),(1.03,2.)))
  self.assertEqual(canonical_pose(self.s,self.a)[1],0)
  shot=dict(self.s,eye_cm="70,200,5154",aim="0,180,0")
  self.assertAlmostEqual(canonical_pose(shot,self.a)[1],0)
 def test_fail_camera_and_seat_and_contact(self):
  for k,v in (("first_person","1"),("diagnostic_eye","0"),("eye_cm","130.5,200,5154")):
   with self.assertRaises(ValueError):canonical_pose(dict(self.s,**{k:v}),self.a)
  for k,v in (("water","1"),("pawn_relocated","1"),("seat_cm","103,200,5112"),("pivot_cm","100,200,5155")):
   with self.assertRaises(ValueError):canonical_anchor(dict(self.a,**{k:v}),(1.,2.),(1.03,2.))
if __name__=="__main__":unittest.main()

import unittest
from LivingGroundWind import offset
from math import hypot
class RootWind(unittest.TestCase):
 def test_root_calm_and_direction(self):
  self.assertEqual(offset(0,0,70,10,0,2,1),(0,0,0))
  self.assertEqual(offset(70,0,70,0,0,2,1),(0,0,0))
  self.assertGreater(offset(70,0,70,8,0,2,1)[0],0)
  self.assertLess(offset(70,0,70,-8,0,2,1)[0],0)
 def test_tip_flex_and_natural_temporal_motion(self):
  for kind in (1,2,3):
   a=offset(90,0,90,8,3,0,kind)
   b=offset(90,0,90,8,3,1,kind)
   self.assertNotEqual(a,b)
   root=offset(10,0,90,8,3,0,kind)
   self.assertLess(hypot(*root[:2]),hypot(*a[:2])*.04)
 def test_bounded_across_world_variation(self):
  for speed in (0,1,5,20,80):
   for height in (10,40,140,300):
    for t in range(30):
     for kind in (1,2,3):
      a=offset(height,0,height,speed,0,t,kind,2)
      self.assertLessEqual(hypot(*a[:2]),36*1.11)
      self.assertGreaterEqual(a[-1],-36*.26)

 def test_root_anchored_phase_varies_spatially_without_proxy_jump(self):
  a=offset(90,0,90,8,3,2,1,center=(512.,783.))
  same_root=offset(90,0,90,8,3,2,1,center=(512.,783.))
  neighbor=offset(90,0,90,8,3,2,1,center=(622.,841.))
  tiny_drift=offset(90,0,90,8,3,2,1,center=(512.001,783.001))
  self.assertEqual(a,same_root)
  self.assertNotEqual(a,neighbor)
  self.assertLess(hypot(a[0]-tiny_drift[0],a[1]-tiny_drift[1]),.01)

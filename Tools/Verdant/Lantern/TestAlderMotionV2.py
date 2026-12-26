import math,unittest
from AlderMotionV2 import bounded_offset,V1_SHA,V2_SHA
class BoundedTinySource(unittest.TestCase):
 def test_exact_root_and_calm(self):
  self.assertEqual(bounded_offset((5,0,0),0,85.678,40,1,1,(100,100,20),(1,0),1,0),(0,0,0))
  self.assertEqual(bounded_offset((10,5,85.678),0,85.678,40,1,0,(100,100,20),(1,0),1,0),(0,0,0))
 def test_observed_tiny_source_cannot_fold_horizontally(self):
  h=85.678
  result=bounded_offset((30,20,h),0,h,45,1,1,(180,-70,40),(1,0),2,0)
  self.assertGreater(math.hypot(result[0],result[1]),1)
  self.assertLess(math.sqrt(sum(x*x for x in result)),h*.075)
 def test_adult_lower_relative_cap_and_source_branch_phase_preserved(self):
  h=2100
  a=bounded_offset((100,100,h),0,h,200,1,1,(1000,0,0),(1,0),1,0)
  b=bounded_offset((100,100,h),0,h,200,1,1,(1000,0,0),(1,0),1,.3)
  self.assertLess(math.sqrt(sum(v*v for v in a)),h*.03)
  self.assertNotEqual(a,b)
  self.assertNotEqual(V1_SHA,V2_SHA)
if __name__=="__main__":unittest.main()

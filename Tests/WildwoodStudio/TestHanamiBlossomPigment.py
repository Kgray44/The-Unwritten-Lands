import sys,unittest
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
from HanamiBlossomPigment import exact_mask,derive,stats
class Pigment(unittest.TestCase):
 def test_only_exact_petal_island(self):
  a=np.zeros((16,16,4),np.uint8)
  a[1:6,2:9]=[180,165,205,255]
  a[9:14,9:15]=[40,130,60,255]
  a[0,0]=[20,22,24,0]
  c={"seed_px":[4,4],"nonzero_pixels":35,"opaque_pixels":35,"bounds_xyxy":[2,1,9,6]}
  m=exact_mask(a,[c]);self.assertEqual(m.sum(),35)
  for mode in ("Blush","Pale"):
   b=derive(a,m,mode);self.assertTrue(np.array_equal(a[~m],b[~m]))
   self.assertTrue(np.array_equal(a[:,:,3],b[:,:,3]))
   self.assertTrue(np.all(b[m,0]>b[m,2]))
   self.assertLess(stats(a,b,m)["max_abs_linear_luminance_error"],.01)
 def test_wrong_topology_refuses(self):
  a=np.zeros((8,8,4),np.uint8);a[1:3,1:3]=[180,165,205,255]
  c={"seed_px":[1,1],"nonzero_pixels":5,"opaque_pixels":4,"bounds_xyxy":[1,1,3,3]}
  with self.assertRaises(AssertionError):exact_mask(a,[c])
 def test_nonzero_edge_preserved_alpha(self):
  a=np.zeros((6,6,4),np.uint8);a[1:4,1:4]=[200,180,220,255];a[0,1]=[180,160,200,5]
  c={"seed_px":[2,2],"nonzero_pixels":10,"opaque_pixels":9,"bounds_xyxy":[1,0,4,4]}
  m=exact_mask(a,[c]);b=derive(a,m,"Blush");self.assertEqual(b[0,1,3],5)
if __name__=="__main__":unittest.main()

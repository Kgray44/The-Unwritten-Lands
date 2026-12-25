import sys,unittest
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools'))
from StudioBermudaAlphaEdge import candidate,interior
class AlphaEdge(unittest.TestCase):
 def test_boundary_only(self):
  rgb=np.zeros((9,9,3),np.uint8);a=np.zeros((9,9),np.uint8);a[2:7,2:7]=255;rgb[2:7,2:7]=[84,110,35];rgb[2,3]=0;rgb[4,4]=0
  plain,p=candidate(rgb,a,False,2);repair,r=candidate(rgb,a,True,2);m=a>0
  np.testing.assert_equal(plain[m],rgb[m]);np.testing.assert_equal(repair[4,4],rgb[4,4]);np.testing.assert_equal(repair[2,3],rgb[3,3]);self.assertEqual(r['edge_repaired'],1);self.assertEqual(p['edge_repaired'],0)
  np.testing.assert_equal(repair[interior(m)],rgb[interior(m)]);self.assertEqual(repair.dtype,np.uint8);self.assertTrue(r['opacity_untouched'])
 def test_padding_no_wrap_or_unbounded(self):
  a=np.zeros((10,12),np.uint8);a[1:4,0:3]=255;rgb=np.zeros((10,12,3),np.uint8);rgb[a>0]=[90,115,40]
  out,r=candidate(rgb,a,False,1);self.assertTrue((out[:,11]==0).all());self.assertEqual(r['exterior_padded'],11)
  with self.assertRaises(ValueError):candidate(rgb,a,False,9)
if __name__=='__main__':unittest.main()
import unittest
import numpy as np
from WindRendered import patch_motion,summarize

class RenderMotionTests(unittest.TestCase):
    def test_known_moving_texture_retains_stationary_root(self):
        rng=np.random.default_rng(73);a=rng.uniform(0,255,(180,180)).astype(np.float32);b=a.copy()
        b[15:90,12:168]=a[15:90,8:164]
        root=summarize(patch_motion(a,b,(20,110,160,170)))
        crown=summarize(patch_motion(a,b,(25,25,150,80)))
        self.assertEqual(root["median_motion_px"],0.)
        self.assertEqual(crown["median_dx_dy"],[4.,0.])
    def test_ambiguous_uniform_crop_not_proof(self):
        a=np.full((100,100),12,dtype=np.float32)
        self.assertEqual(summarize(patch_motion(a,a,(0,0,100,100)))["status"],"INSUFFICIENT_TEXTURE")
if __name__=="__main__":unittest.main()

import unittest
import numpy as np
from WindPyramid import coarse_motion
class PyramidMotion(unittest.TestCase):
    def test_real_large_texture_displacement_resolved(self):
        rng=np.random.default_rng(2026)
        a=rng.uniform(0,255,(280,280)).astype(np.float32)
        # Build a blurred natural-like texture from local means with detail,
        # shifted beyond the original seven-pixel search range.
        a=(a+np.roll(a,1,0)+np.roll(a,-1,0)+np.roll(a,1,1)+np.roll(a,-1,1))/5
        b=np.roll(np.roll(a,28,1),-12,0)
        rows=coarse_motion(a,b,(92,92,184,184))
        self.assertGreaterEqual(len(rows),6)
        self.assertTrue(all(abs(x[2]-28)<=1 and abs(x[3]+12)<=1 for x in rows))
    def test_unrelated_texture_not_accepted(self):
        rng=np.random.default_rng(12)
        a=rng.uniform(0,255,(220,220)).astype(np.float32)
        b=rng.uniform(0,255,(220,220)).astype(np.float32)
        self.assertEqual(coarse_motion(a,b,(85,85,135,135)),[])
if __name__=="__main__":unittest.main()

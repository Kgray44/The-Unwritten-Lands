"""Test only the screen displacement estimator, without reading game footage."""
import unittest
import numpy as np
from LookReport import landmark_shifts


class LandmarkTests(unittest.TestCase):
    def test_offset_sign_and_no_match(self):
        rng=np.random.default_rng(31)
        panel=rng.uniform(16.,208.,(550,1014)).astype(np.float32)
        for n in (-11,0,9):
            with self.subTest(pixels=n):
                self.assertEqual(landmark_shifts(panel,np.roll(panel,n,axis=0)+9.),[n]*5)
        self.assertEqual(landmark_shifts(panel,np.roll(panel,24,axis=0)),[])
        self.assertEqual(landmark_shifts(panel,np.flipud(panel)),[])
        self.assertEqual(landmark_shifts(panel*0.,panel),[])
        repeated=np.tile(panel[:10],(55,1))
        self.assertEqual(landmark_shifts(repeated,repeated),[])

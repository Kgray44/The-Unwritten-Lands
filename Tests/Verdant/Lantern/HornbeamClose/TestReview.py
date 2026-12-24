import unittest,numpy as np
from PIL import Image,ImageFilter
from Review import local_match,track,motion_pair
class Tests(unittest.TestCase):
    def test_subpixel_and_reversible(self):
        rng=np.random.default_rng(42);a=np.asarray(Image.fromarray(np.uint8(rng.uniform(0,255,(256,256)))).filter(ImageFilter.GaussianBlur(1.1)),dtype=np.float32);a=np.clip((a-127)*3+127,0,255)
        b=np.asarray(Image.fromarray(a).transform((256,256),Image.Transform.AFFINE,(1,0,-1.4,0,1,.7),Image.Resampling.BILINEAR))
        q=local_match(a,b,128,128)
        self.assertIsNotNone(q);self.assertLess(abs(q[0]-1.4),.5);self.assertLess(abs(q[1]+.7),.5)
        matches,total=track(a,b,(60,60,196,196));self.assertGreater(len(matches),total*.5)
    def test_flat_rejected(self):
        a=np.ones((256,256),np.float32)
        self.assertIsNone(local_match(a,a,128,128))
if __name__=="__main__":unittest.main()

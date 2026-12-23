import unittest
from AlderMotion import controls,offset

def w(x,y,z,mask=1.,ratio=1.,time=.8,seed=.13):
    return offset((x,y,z),0.,2000.,500.,mask,ratio,(60.,20.,3.),(1.,0.),time,seed)

class AlderMotionTests(unittest.TestCase):
    def test_roots_fixed_and_calm(self):
        self.assertEqual(w(100,0,0),(0,0,0))
        self.assertEqual(w(100,0,40),(0,0,0))
        self.assertEqual(w(100,300,1700,ratio=0),(0,0,0))
    def test_progressive_trunk_bend_not_whole_rigid_rotation(self):
        a,b,c=[controls(z,0,2000,0,0,1)[0] for z in (200,900,1800)]
        self.assertLess(a,b);self.assertLess(b,c)
        self.assertGreater(c/b,2.0)
    def test_branch_mask_respected_and_spatial_flutter(self):
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,mask=0))
        self.assertNotEqual(w(300,100,1500),w(-300,-100,1500))
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,time=1.1))
        self.assertNotEqual(w(300,100,1500),w(300,100,1500,seed=.4))
    def test_bounded_fine_motion(self):
        a=w(300,100,1800,mask=1,ratio=2)
        b=w(300,100,1800,mask=0,ratio=2)
        self.assertLess(sum((x-y)**2 for x,y in zip(a,b))**.5,4.)
if __name__=="__main__":unittest.main()

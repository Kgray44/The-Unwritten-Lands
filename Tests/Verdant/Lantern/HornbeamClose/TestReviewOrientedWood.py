import unittest
import numpy as np
from ReviewOrientedWood import match,dark_stem,profile,segment
class OrientedWoodTests(unittest.TestCase):
    def test_actual_direction_math_on_synthetic_line(self):
        y,x=np.indices((180,180));a=210.-135.*np.exp(-((y-85.)/2.0)**2);b=210.-135.*np.exp(-((y-87.)/2.0)**2)
        q=match(a,b,(90.,85.),(1.,0.));self.assertIsNotNone(q);self.assertLess(abs(q[0]-2.),.3)
        q=match(a,a,(90.,85.),(1.,0.));self.assertIsNotNone(q);self.assertLess(abs(q[0]),.3)
        self.assertEqual(segment(a,b,[[25,85],[145,85]])['status'],'MEASURED_NORMAL_COMPONENT_ONLY')
    def test_no_sky_flank_or_texture_not_measured(self):
        a=np.ones((180,180))*80.;self.assertFalse(dark_stem(profile(a,(90.,85.),(1.,0.))));self.assertIsNone(match(a,a,(90.,85.),(1.,0.)))
        y,x=np.indices((180,180));edge=np.where(y<85,210.,40.);self.assertIsNone(match(edge,edge,(90.,85.),(1.,0.)))
if __name__=='__main__':unittest.main()

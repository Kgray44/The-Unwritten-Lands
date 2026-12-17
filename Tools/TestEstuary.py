import math
import unittest
import Estuary
from TestRillShader import footfalls
from RillMaterial import surface_code


class Mouth(unittest.TestCase):
    def test_common_wave(self):
        code=Estuary.displacement()
        self.assertIn("swashZ = strength",code)
        self.assertIn("lerp(rise,swashZ-.058-z,contact)",code)
        self.assertIn("smoothstep(-.69,-.025,d)",code)
        self.assertIn("ClockSeconds+TimeOffset",code)
        self.assertNotIn("const double",code)

    def test_new_packet_only_at_zero_weight(self):
        code=Estuary.shade(surface_code(footfalls()))
        self.assertIn("2*(int)floor(t*.71+i*.5)-i",code)
        self.assertIn("q += driftSeed",code)
        self.assertIn(footfalls(),code)
        for i in (0,1):
            for k in range(1,100):
                t=(k-.5*i)/.71
                before=(t-1.e-6)*.71+.5*i
                after=(t+1.e-6)*.71+.5*i
                self.assertNotEqual(math.floor(before),math.floor(after))
                for u in (before,after):
                    self.assertLess(.5-.5*math.cos(math.tau*(u%1.)),1.e-10)
                for sample in (before+.21,after+.21):
                    self.assertNotEqual(2*math.floor(sample)-i,
                                        2*math.floor(sample+.5+.5*(1-2*i))-(1-i))

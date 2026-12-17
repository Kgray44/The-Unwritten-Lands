import unittest
from DriftingWake import WAKE, candidate
from Estuary import shade
from RillMaterial import surface_code
from TestRillShader import footfalls


class Wake(unittest.TestCase):
    def test_distinct_trailing_crest(self):
        def ridge(r):
            return .84*2**(-246*r*r)+.29*2**(-315*(r+.16)**2)
        self.assertIn("tail = frontR+.16",WAKE)
        self.assertIn(".84*exp2(-246.*frontR*frontR)+.29*exp2(-315.*tail*tail)",WAKE)
        self.assertGreater(ridge(0.),2*ridge(-.16))
        # Unequal amplitudes shift the trough toward the smaller crest.
        trough=min(ridge(-i*.001) for i in range(1,160))
        self.assertLess(trough,.93*ridge(-.16))
        self.assertLess(ridge(.12),.1)

    def test_preserve_rain_and_normals(self):
        rings=footfalls()
        original=shade(surface_code(rings))
        trial=candidate(original,rings)
        self.assertEqual(original.split(rings),trial.split(WAKE))
        self.assertIn("32.*frontR",WAKE)
        self.assertIn("age>=0. && age<1.2",WAKE)
        self.assertIn("traces+.76*flecks",WAKE)
        with self.assertRaises(ValueError):
            candidate(original+"// hand edit",rings)

    def test_bounded_signed_transport(self):
        self.assertIn("flow*(.56*age/(1.+.65*speed))",WAKE)
        for u in (-2.4,-.45,0.,.45,2.4):
            for frame in range(73):
                age=frame/60.
                drift=u*(.56*age/(1.+.65*abs(u)))
                self.assertGreaterEqual(u*drift,0.)
                self.assertLessEqual(abs(drift),.53*age)
                self.assertGreater(.09+1.35*age,abs(drift))
                if not u or not frame:
                    self.assertEqual(drift,0.)

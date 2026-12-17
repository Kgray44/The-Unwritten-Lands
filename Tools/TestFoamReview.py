import unittest
from FoamReview import batch, tracks, distance_error


class WetBatch(unittest.TestCase):
    def test_displacement_including_curved_return_and_wrong_speed(self):
        # Constant acceleration from (-80,0) to (0,80) cm/s over 0.25 s.
        a=(0.,0.,0.,0.,0.,-80.,0.,1.)
        b=(.25,.25,-10.,10.,0.,0.,80.,1.)
        self.assertIn("p99 0.00%",distance_error({1:[a,b]}))
        with self.assertRaises(ValueError):
            distance_error({1:[a,(*b[:2],-5.,5.,*b[4:])]})
        with self.assertRaises(ValueError):
            distance_error({1:[a,(1.,*b[1:])]})

    def setUp(self):
        self.dry="-CheckFleckWater\n"+"".join(
            f"GENESIS_FOAM_BATCH t={i/60:.5f} wet={i/6000:.6f} probes=74\n" for i in range(3600))
        self.wet=self.dry+"-FleckShower\n"+"".join(
            f"GENESIS_FLECK_WEATHER t={t} target={v} wet=0.00\n"
            for t,v in [(12,1.),(13.5,.12),(14.5,.88),(19,"mouth"),(21,0.),(22.25,1.),(28,0.),(33,"ford")])

    def test_requires_changing_samples_in_each_window(self):
        self.assertIn("266400",batch(self.wet))
        for invalid in (self.wet.replace("target=mouth","target=ford"),
                        self.wet+"Ensure condition failed",
                        self.wet.replace("probes=74","probes=393",1),
                        self.wet.replace("wet=0.","wet=0.000000 ignored=0.")):
            with self.assertRaises(ValueError):
                batch(invalid)

    def test_requires_identical_reference_tracks(self):
        sample="GENESIS_FLECK id=6 t=3.25 age=0.25 x=3 y=4 z=5 vx=-1 vy=8 fade=0.7\n"
        trace=sample*5000
        self.assertIn("PASS",batch(self.dry+trace,trace))
        for wrong in (trace.replace("vx=-1","vx=1",1),trace+sample,""):
            with self.assertRaises(ValueError):
                batch(self.dry+trace,wrong)
        with self.assertRaises(ValueError):
            tracks(sample.replace("z=5","z=nan"))

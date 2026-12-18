import unittest
from FoamReview import batch, tracks, distance_error, midpoints, drift


class WetBatch(unittest.TestCase):
    def test_replay_diagnosis(self):
        a="GENESIS_FLECK id=87 t=5 age=.1 x=1 y=2 z=3 vx=8 vy=1 fade=.5"
        pair=a+"\n"+a.replace("id=87","id=2147483649")
        summary=drift(pair,pair.replace("x=1 ","x=1.01 "))
        self.assertIn("boots=1 ambient=1",summary)
        self.assertIn("max shift=0.010000 cm",summary)
        self.assertIn("identities",drift(a,pair))
        self.assertIn("time",drift(a,a.replace("t=5","t=6")))
        self.assertIn("count",drift(a,a+"\n"+a))

    def test_ambient_turn_requires_each_tick(self):
        samples=["GENESIS_FLECK id=87 t=18.1 age=4.0167 x=0 y=0 z=0 vx=60 vy=0 fade=1"]
        for i in range(1,15):
            v="60,0" if i<=7 else "0,60"
            samples.append(f"GENESIS_FOAM_STEP id=87 t={18.1+i/60:.6f} dt=.01666667 raw={v} v={v}")
        samples.append("GENESIS_FLECK id=87 t=18.3333 age=4.2500 x=7 y=7 z=0 vx=0 vy=60 fade=1")
        data="\n".join(samples)
        self.assertIn("PASS 1",midpoints(data,bend=True))
        self.assertIn("PASS 1",midpoints(data.replace("t=18.","t=19."),bend=True))
        with self.assertRaises(ValueError):
            midpoints(data.replace("age=4.0167","age=4.1"),bend=True)
        for bad in (data.replace(samples[5],""),data.replace("y=7 ","y=7.01 "),
                    data.replace("id=87","id=88"),data.replace(samples[1],samples[2])):
            with self.assertRaises(ValueError):
                midpoints(bad,bend=True)

    def test_midpoint_coverage_and_displacement(self):
        data=("\nGENESIS_FLECK id=2147483656 t=3.1 age=0.1 x=0 y=1 z=4 vx=20 vy=0 fade=1"
              "\nGENESIS_FOAM_STEP id=2147483656 t=3.12 dt=.02 raw=0,2 v=20,-10"
              "\nGENESIS_FOAM_STEP id=2147483656 t=3.14 dt=.02 raw=0,2 v=10,20"
              "\nGENESIS_FLECK id=2147483656 t=3.14 age=0.14 x=.6 y=1.2 z=4 vx=10 vy=20 fade=1")
        self.assertIn("PASS 1",midpoints(data))
        for wrong in (data.replace("v=10,20","v=10,-20"),data.replace("dt=.02","dt=.01"),
                      data.replace("t=3.12","t=3.13")):
            with self.assertRaises(ValueError):
                midpoints(wrong)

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

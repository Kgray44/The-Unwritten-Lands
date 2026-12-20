import sys
import unittest
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import LeadDecay as decay


def sample():
    # A constant positive output stripe survives, even after its transient
    # goes away. The late-range test must retain that nonzero signed value.
    phases=[(i%11,0) for i in range(100)]
    peaks=[(x*.05,4+x*.1+float(i<20)) for i,(x,_) in enumerate(phases)]
    stripes=[]
    for i,(_,value) in enumerate(peaks):
        pair=dict(scene=dict(delta=0.,flanks=.25),output=dict(delta=value,flanks=77.))
        stripes.append(dict(f=975+i,A=pair,B=pair))
    return dict(run="test",delete=979,undo=1075,steps=[1/24]*100,jitter=phases,
                bound="0",switches={},submission_ms=[(i-3)*110 for i in range(100)],
                stripes=stripes,contrast={i:peaks for i in decay.LeadAfter.SPOTS})


class Decay(unittest.TestCase):
    def test_matched_cycle_and_clocks(self):
        x=decay.analyse(sample())
        self.assertEqual((x["period"],x["reference_first"],x["reference_last"]),(11,1042,1074))
        scene=x["stripes"][18]["scene"]["contrast"]
        self.assertEqual(scene["state"],"no_excess_over_late_range")
        self.assertIsNone(scene["first_sustained"])
        y=x["line"][20]["brightness"]
        self.assertEqual(y["state"],"returned_to_late_range")
        self.assertAlmostEqual(y["reference_median"],4.5)
        self.assertEqual(y["last_outside"],dict(frame=994,ticks_after_installed=16,
                         simulated_ms=666.667,submitted_ms=1760))
        self.assertEqual(y["first_sustained"]["frame"],995)
        self.assertEqual(x["last_sample"]["simulated_ms"],4000.)

    def test_drifting_or_short_tail(self):
        steady=decay.compare_tail([5.]*96,11)
        self.assertEqual(steady["state"],"no_excess_over_late_range")
        self.assertEqual(steady["reference_median"],5.)
        for data,state in ((list(range(96)),"late_drift"),(list(reversed(range(96))),"late_drift"),
                           ([1.]*53+[0.]*43,"right_censored")):
            row=decay.compare_tail(data,11)
            self.assertEqual(row["state"],state)
            self.assertIsNone(row["first_sustained_index"])
        self.assertEqual(decay.compare_tail([1.]*52+[0.]*44,11)["state"],"returned_to_late_range")

    def test_refuse_broken_observations(self):
        for key,value in (("stripes",None),("undo",991),("steps",[.05]*100),
                          ("jitter",list(range(100))),("submission_ms",[0])):
            with self.assertRaises(ValueError):
                decay.analyse({**sample(),key:value})
        with self.assertRaises(ValueError):
            decay.compare_tail([0.]*95+[float("nan")],11)
        with self.assertRaises(ValueError):
            decay.period([0,1,0,2]*24)


if __name__=="__main__":
    unittest.main()

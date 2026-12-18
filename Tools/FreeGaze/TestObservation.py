import unittest
from ObservationReport import brake, provenance


class CaptureComparison(unittest.TestCase):
    def test_reject_rebound_and_stale_follow(self):
        def trial(samples):
            return brake([[0.]]+[[-x] for x in samples],0,1,len(samples)+1)
        good=list(range(15,-1,-1))
        self.assertEqual(trial(good),[15,9,3,0])
        for bad in (good[:10]+[7,4,2,1,0],good[:-1]+[-1],good[:-4],[0]*16):
            with self.assertRaises(ValueError):
                trial(bad)

    def test_require_complete_distinct_films(self):
        def film(start):
            return "".join(f'Tracing Screenshot "ScreenShot{i:05d}" taken with size: 1014 x 550\n'
                           for i in range(start,start+600))
        a,b=film(0),film(600)
        stamp="GAZE_STRIDE v8 profile=trail\nGAZE_HUMAN_FOLLOW enabled\n"
        self.assertEqual(provenance(a,stamp+b,"trail"),([0,599],[600,1199]))
        for bad in (b,stamp+a,stamp+film(599),stamp+b[70:],stamp+b+b,stamp.replace("trail","full")+b):
            with self.assertRaises(ValueError):
                provenance(a,bad,"trail")

from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parent))
from TestMotion import sample
from ScaleReview import intervals


def segment(f,group,primary,screen=None):
    v,b=sample(f)[:2]
    v=v.replace("1280,720","2560,1600").replace("primary=0,0,2560,1600","primary=0,0,"+primary)
    b=b.replace("1280,720","2560,1600")
    if screen is None:
        screen=group
    return "\n".join([v+" scale=1",b,f"RAD_SCALE f={f} group={group} groupBy=2 screen={screen} "
                      "screenBy=2 mode=1 base=100 multiplier=1 low=0 high=0 thin=0 foliage=0 "
                      "range=3 flicker=1 keep=.3"])+"\n"


class ScaleReviewTest(unittest.TestCase):
    def test_transitions_and_return_to_automatic(self):
        text=(segment(1,0,"1507,942")+segment(2,75,"1920,1200")+segment(3,85,"2176,1360")+
              segment(4,100,"2560,1600")+segment(5,100,"2560,1600")+segment(6,0,"1507,942"))
        spans=intervals(text+"RAD_STOP pending=0",1,6)
        self.assertEqual([(x["first"],x["last"]) for x in spans],[(1,1),(2,2),(3,3),(4,5),(6,6)])
        self.assertTrue(all(x["state"]["matches_prediction"] for x in spans))
        self.assertEqual([x["state"]["equal_pixels"] for x in spans],[False,False,False,True,False])

    def test_override_not_a_setting_match(self):
        t=segment(1,0,"2560,1600",100)+"RAD_STOP pending=0"
        def state(text):
            return intervals(text,1,1)[0]["state"]
        self.assertEqual(state(t)["intent"],"different_requests")
        self.assertEqual(state(t.replace("screenBy=2","screenBy=8"))["intent"],"override")
        self.assertFalse(state(t.replace("screen=100","screen=0"))["matches_prediction"])
        self.assertIsNone(state(t.replace("dynamic=1","dynamic=3"))["matches_prediction"])
        self.assertTrue(state(t.replace("foliage=0","foliage=1"))["thin_requested"])
        self.assertFalse(state(t.replace("thin=0 foliage=0","thin=-1 foliage=1"))["thin_requested"])
        self.assertIsNone(state(t.replace("thin=0","thin=-9999"))["thin_requested"])

    def test_refuse_partial(self):
        data=segment(1,0,"1507,942")
        for test in [data+data,data.replace("base=100",""),data.replace("RAD_BUFFER","skip"),
                     data.replace("thin=0","thin=nan"),data.replace("RAD_SCALE","skip")]:
            with self.assertRaises(ValueError):
                intervals(test+"RAD_STOP pending=0",1,1)

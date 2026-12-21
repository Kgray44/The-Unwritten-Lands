"""Gap motion on controlled, synthetic depth masks."""
import sys
from pathlib import Path
import unittest

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CrownGaps as gaps


class Gaps(unittest.TestCase):
    def test_connected_openings(self):
        # A split then a join must count the original region only once.
        case=np.array([[2,2,2,0],[1,0,1,0],[1,1,1,0],[0,0,0,9]],float)
        self.assertEqual(gaps.largest_opening(case),11)
        self.assertEqual(gaps.largest_opening(case.T),11)
        case[-1,-1]=13
        self.assertEqual(gaps.largest_opening(case),13)
        self.assertEqual(gaps.largest_opening(case*0),0)

    def test_squares(self):
        mask=np.zeros((9,11),bool)
        mask[4,5]=True
        for radius in (1,2,3,4):
            result=gaps.interiors(mask,radius)
            for y,x in np.ndindex(mask.shape):
                inside=radius<=x<11-radius and radius<=y<9-radius
                self.assertEqual(result[y,x],inside and max(abs(x-5),abs(y-4))>radius)

    def test_crown_clock_and_sun(self):
        common=dict(c="0,0,1",u="1,0,0",v="0,.5625,0",jitter="0,0",source=(24,312,.5357),crown="same")
        hidden=np.zeros((900,1600),bool)
        def run(gust):
            return {1:(dict(common,station="A2",sight="0",gust=gust),hidden),
                    2:(dict(common,station="A2-away",sight="1",gust=gust),hidden)}
        pairs=[(run("0"),run("0")),(run(".1"),run(".1"))]
        up,away=gaps.review(pairs,wind=True)
        self.assertEqual(up["net"],0)
        self.assertFalse(up["hemMatched"])
        self.assertEqual(up["largestSkyPct"],[100,100])
        self.assertNotIn("net",away)
        self.assertIn("trial",away)
        pairs[1][0][1][0]["crown"]="changed"
        up,_=gaps.review(pairs,wind=True)
        self.assertEqual(up["rejected"],["crown"])
        self.assertNotIn("net",up)

    def test_balanced_turnover(self):
        ctrl=dict(station="A2",sight="0",c="0,0,1",u="1,0,0",v="0,.5625,0",jitter="0,0",source=(24,312,.5357))
        a,b,hidden=(np.zeros((900,1600),bool) for _ in range(3))
        a[450,700]=True
        b[450,899]=True
        pairs=[({1463:(ctrl,visible)},{1463:(ctrl,hidden)}) for visible in (a,b)]
        row,=gaps.review(pairs)
        self.assertEqual(row["net"],0)
        self.assertEqual(row["opened"],row["closed"])
        self.assertEqual(row["65"]["hitByTrial"][0],1)
        bad=hidden.copy()
        bad[10,10]=True
        pairs[1][1][1463]=(ctrl,bad)
        row,=gaps.review(pairs)
        self.assertEqual((row["hiddenFlips"],row["inCap"]),(1,0))
        self.assertNotIn("net",row)
        pairs[1][1][1463]=(dict(ctrl,gust=".1"),hidden)
        row,=gaps.review(pairs)
        self.assertEqual(row["rejected"],["gust"])
        self.assertNotIn("65",row)


if __name__=="__main__":
    unittest.main()

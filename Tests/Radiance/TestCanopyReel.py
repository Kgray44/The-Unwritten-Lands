"""Regression tests for the paired forest walks. No Unreal launch."""
import unittest
from unittest.mock import patch
import numpy as np

import CanopyReel
import CanopyPace
import ForestLight


class Walk(unittest.TestCase):
    def test_frame_pairs(self):
        frame=("a",dict(sim=4.,eye="1,2,3"),"jitter","wind",.4)
        clip=[[frame]*23,[frame]*24]
        other=[list(x) for x in clip]
        other[1][-1]=("b",*frame[1:-1],.6)
        self.assertEqual([c["gust"] for c in CanopyReel.pair(clip,other)],[0,1])
        for column in (1,2,3):
            bad=list(frame)
            bad[column]=dict(sim=5.) if column==1 else "changed"
            other[1][-1]=tuple(bad)
            with self.assertRaises(ValueError):
                CanopyReel.pair(clip,other)
        other[1].pop()
        with self.assertRaises(ValueError):
            CanopyReel.pair(clip,other)

    def test_timing(self):
        a=np.arange(100,dtype=float)[:,None]+np.ones((100,len(CanopyPace.METRICS)))
        before=(("stand","eye"),a)
        after=(before[0],a+1)
        self.assertEqual(CanopyPace.compare(before,after)["metrics"]["GPUTime"],
                         dict(original=[50,95,99],palmate=[51,96,100]))
        for b in ((("stand","changed"),a),(before[0],a[:-1])):
            with self.assertRaises(ValueError):
                CanopyPace.compare(before,b)

    def test_reject_incompatible_modes(self):
        with patch.object(ForestLight.UnrealLease,"run",side_effect=AssertionError("unexpected launch")):
            for flags in [dict(hidden=True),dict(reel=True),dict(living=4),dict(canopy_wind=True),
                          dict(reverse=True),dict(floor="control"),dict(groves="control"),dict(sun_pair=True)]:
                with self.assertRaises(ValueError):
                    ForestLight.run("ForestLight171Test","Default",False,crossing="A",pace="field",**flags)

    def test_identity(self):
        flags=ForestLight.canopy_args("up",False,6)
        self.assertEqual(flags[-2:],["-ShoulderCanopy","-SugarLiftCanopy"])
        self.assertFalse(any(" " in f for f in flags))
        for mode in (0,1,2,3,4):
            with self.assertRaises(RuntimeError):
                ForestLight.check_meshes("WOODLAND_SHOULDER active=1",mode)


if __name__=="__main__":
    unittest.main()

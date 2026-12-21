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

    def test_scene_sky(self):
        # Mirror-image half caps have identical total sky with complete turnover.
        stamp=dict(c="0,0,1",u="1,0,0",v="0,0.5625,0",sight="0",source=(24,-48,.5357),
                   jitter="0,0",crown="steady",gust="0.1")
        cd=CanopyReel.cd
        left=np.zeros((cd.H,cd.W),dtype=bool)
        left[:,:cd.W//2]=True
        compare=CanopyReel.sky_change
        np.testing.assert_allclose(compare((stamp,left),(stamp,~left)),[50,50,50,50],atol=1.e-6)
        np.testing.assert_allclose(compare((stamp,left),(stamp,left)),[50,50,0,0],atol=1.e-6)
        for bad in (dict(stamp,sight="1"),dict(stamp,gust="0.2"),dict(stamp,crown="other")):
            with self.assertRaises(ValueError):
                compare((stamp,left),(bad,left))

    def test_valley_display(self):
        package=ForestLight.Package
        for place,n,mesh in [("Wildwood",955,"Palmate"),("Corrie",135,"Bankwood"),("Ridge",46,"Bankwood")]:
            seats=f"WOODLAND_SEATS total={package.BELTS[place][2]} missing=0\n"
            tree=f"WILDWOOD_HILLSIDE mesh=SM_{mesh}_Vault count={n}\n"
            other="Bankwood" if mesh=="Palmate" else "Palmate"
            self.assertTrue(package.vault_ready(tree+seats,place))
            for bad in (tree, seats, tree*2+seats, tree+seats*2, tree.replace(mesh,other)+seats,
                        tree+seats.replace("missing=0","missing=01"),tree+seats+seats.replace("missing=0","missing=1"),
                        tree.replace(str(n),str(n+1))+seats):
                self.assertFalse(package.vault_ready(bad,place))

    def test_timing(self):
        a=np.arange(100,dtype=float)[:,None]+np.ones((100,len(CanopyPace.METRICS)))
        before=(("stand","eye"),a)
        after=(before[0],a+1)
        self.assertEqual(CanopyPace.compare(before,after)["metrics"]["GPUTime"],
                         dict(original=[50,95,99],palmate=[51,96,100]))
        for b in ((("stand","changed"),a),(before[0],a[:-1])):
            with self.assertRaises(ValueError):
                CanopyPace.compare(before,b)

    def test_reverse(self):
        def run(index,bad=-1):
            frames=[(i,str(i) if i!=bad else "different") for i in range(10)]
            return (("stand","eye",frames),np.full((10,len(CanopyPace.METRICS)),index))
        # Synthetic +2 per successive run and +1 for the alternative.
        four=[run(10),run(13,2),run(15,4),run(16)]
        result=CanopyPace.matched(four)
        self.assertEqual(result["excluded"],[2,4])
        self.assertEqual(result["first"]["frames"],8)
        self.assertEqual(result["reverse"]["frames"],8)
        self.assertEqual(result["medianPairedChange"]["GPUTime"],1.)
        with self.assertRaises(ValueError):
            CanopyPace.compare(*four[:2])
        with self.assertRaises(ValueError):
            CanopyPace.matched(four[:3])
        four[-1][0][-1][3]=(2,"duplicate")
        with self.assertRaises(ValueError):
            CanopyPace.matched(four)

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

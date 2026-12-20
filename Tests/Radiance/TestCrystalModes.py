import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CrystalModes as cm


def fixture(key):
    m=cm.MODES[key]
    w,h=(16*m.scale,9*m.scale) if m.scale else (1336,751)
    flags=('-RadianceCrystal -O11MotionSplit -RadianceCapeVelocity '
           '-RadianceCapeMaterial=/Game/UnwrittenLands/Radiance/M_CapeMotion.M_CapeMotion '
           '-ExecCmds="'+",".join(cm.settings(key))+'"')
    view=dict(primary=f"0,0,{w},{h}",aa=str(m.aa),dofQuality="0",blur="0",cut="0",
              historyPct="200",historySamples="16",dpi="1",scale="1",mode="2",
              jitter="0,0" if m.aa<2 else ".00041,.00024")
    clock=dict(dyn="0",speed="1",fog="1",clamp=str(m.clamp),weight=str(m.weight))
    frames=range(953,1656)
    return SimpleNamespace(view={f:view for f in frames},clock={f:clock for f in frames},rate=60,
        shots=[j+1 for a,b in cm.cw.WINDOWS[60] for j in range(a,b+1)]),flags


class Modes(unittest.TestCase):
    def test_only_one_axis(self):
        original=set(cm.settings("native"))
        self.assertEqual(len(cm.MODES),10)
        for k in cm.MODES:
            with self.subTest(k=k):
                a,s=fixture(k)
                self.assertEqual(cm.verify(a,k,s),tuple(map(int,a.view[953]["primary"].split(",")[2:])))
                if k!="native":
                    self.assertLessEqual(len(set(cm.settings(k))-original),1)
                self.assertNotIn("Sharp",s)

    def test_declines_fallback_and_mixed_runs(self):
        for k,attr,bad in (("75","primary","0,0,1336,751"),("fxaa","aa","4"),
                           ("taa","jitter","0,0"),("off","jitter","0,.1"),
                           ("native","blur",".12"),("auto","scale",".9"),("150","primary","0,0,1600,900")):
            a,s=fixture(k)
            a.view[961][attr]=bad
            with self.subTest(k=k),self.assertRaises(ValueError):
                cm.verify(a,k,s)
        for k in ("tsr","fog"):
            a,s=fixture(k)
            with self.assertRaises(ValueError):
                cm.verify(a,k,s.replace("r.DepthOfFieldQuality 0","r.DepthOfFieldQuality 2"))
            a.clock[960].update(clamp="4",weight=".9")
            with self.assertRaises(ValueError):
                cm.verify(a,k,s)


if __name__=="__main__":
    unittest.main()

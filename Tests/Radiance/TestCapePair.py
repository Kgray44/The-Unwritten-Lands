from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parent))
from TestMotion import sample
import CapePair as cape


def run(trial, reset=False):
    lines = ["WILDWOOD_CANOPY parents=8922 snapshot=abcd"]
    for f in (1,2):
        host = dict.fromkeys(cape.HOST,"0")
        lines += [f"MOTION_HOST f={f} "+" ".join(f"{k}={v}" for k,v in host.items()),
                  f"MOTION_REQUEST frame={f} dt=.04",
                  f"MOTION_CLOTH f={f} id=73 reset=0 wx=600 wy=200 wet=0 gust=.2 pack=0"]
        for tag,vertex in cape.TAGS.items():
            valid = f==2 and not reset
            v,b,p,g = sample(f,tag=tag+"_73",pair=int(valid))
            if tag=="Hem":
                lines.extend([v+" scale=1 method=1 historySamples=16 jitter=0,0 fov=90 blurMax=2 "
                              "iris=4 evBias=.5 format=0 gamut=0 exposure=32",b+" format=18"])
            p = p.replace("vertex=48",f"vertex={vertex}")
            if trial:
                p += (f" uvRequest=1 uvBound=1 uvReset={int(not valid)} uvViewGap=0 "
                      f"uvSourceGap={int(not valid)} uvScreenAdvance=1 uvFinite=1 uvTriangle=2,3,{vertex} ")
                p += ("uvMaxCm=2 uvRefCm=2 uvErrCm=0 uvWorst=1" if valid
                      else "uvMaxCm=0 uvRefCm=-1 uvErrCm=-1 uvWorst=-1")
            lines.extend([p,g])
    return "\n".join(lines+["RAD_STOP pending=0"])


class Paired(unittest.TestCase):
    def test_current_cloth_reference(self):
        a = cape.load(run(False),range(1,3),False)
        text = run(True).replace("xy=30,60","xy=33,64").replace("gust=.2","gust=.3")
        b = cape.load(text,range(1,3),True)
        result = cape.compare(a,b)
        self.assertEqual(result["gust_changed"],2)
        for t in result["tracks"].values():
            self.assertEqual(t["projected_separation_px"]["p50"],5.)
            self.assertEqual(t["trial"]["usable"]["n"],1)
            self.assertEqual(t["common_bins"],["2-5"])

    def test_zero_history_no_claim(self):
        b = cape.load(run(True,True),range(1,3),True)
        a = cape.load(run(False),range(1,3),False)
        t = cape.compare(a,b)["tracks"]["HemRight"]
        self.assertEqual(t["trial"]["usable"]["n"],0)
        self.assertEqual(t["trial"]["submission"],{"interrupted":2})
        self.assertFalse(t["common_bins"])

    def test_different_route_or_unfinished(self):
        a = cape.load(run(False),range(1,3),False)
        for key,change in (("pending=0","pending=2"),("snapshot=abcd","snapshot=abcd1"),
                           ("yaw=0","yaw=3"),("dt=.04","dt=.03"),("format=18","format=10"),
                           ("fov=90","fov=95"),("id=73","id=7"),("uvRequest=1","uvRequest=0")):
            with self.subTest(key=key):
                with self.assertRaises(ValueError):
                    cape.compare(a,cape.load(run(True).replace(key,change),range(1,3),True))
        with self.assertRaises(ValueError):
            cape.load(run(False),range(1,3),True)


if __name__ == "__main__":
    unittest.main()

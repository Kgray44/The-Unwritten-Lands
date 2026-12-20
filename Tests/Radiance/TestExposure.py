from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parent))
from TestMotion import sample
import Exposure as e


def patch(pre):
    return struct.pack(">75e",*([.25*pre]*75)).hex()


def run():
    lines=[]
    for i in (1,2):
        v,b=sample(i)[:2]
        lines.extend([v+f" fov=83 evBias=0 exposure={3*i} luminance=.5 format=0 gamut=0",b+" format=18"])
    for i in (2,1):
        lines.append(f"RAD_LIGHT f={i} key=2 pre={i} eye=1,2,3 aim=4,5,6 a=77,340 b=747,342 "
                     f"rgbA={patch(i)} rgbB={patch(i*4)}")
    return "\n".join(lines+["RAD_STOP pending=0"])


class Exposure(unittest.TestCase):
    def test_invert_pre_not_last_gain(self):
        stats,rows=e.analyse(run(),1,2,"hold19")
        self.assertTrue(stats["fixed_pose"])
        self.assertAlmostEqual(stats["eye_gain_stops"]["span"],1)
        self.assertEqual(stats["A"]["centre_stops"]["span"],0)
        self.assertAlmostEqual(rows[1]["B"]["median"],1)
        self.assertAlmostEqual(rows[0]["A"]["median"],.25)
        self.assertEqual(rows[0]["f"],1)

    def test_nonfinite_and_endpoints(self):
        for raw in ("fc00","7c00","7e00","?", "0"):
            with self.assertRaises(ValueError):
                e.tile(raw*75,1)
        for pre in (0,-1,float("nan")):
            with self.assertRaises(ValueError):
                e.tile("0000"*75,pre)
        s=e.tile("7bff"+"b800"+"0000"*73,1)
        self.assertEqual((s["half_limit"],s["negative"]),(1,1))
        self.assertEqual(s["rgb_peak"],65504)

    def test_require_correspondence(self):
        for src,dst in (("a=77,340","a=76,340"),("key=2 pre=1","key=5 pre=1"),
                        ("cut=0","cut=1"),("LIGHT f=2","LIGHT f=1"),
                        ("LIGHT f=1","MISSING f=1"),("pending=0","pending=1"),
                        ("aim=4","aim=nan"),("RAD_STOP","RAD_LIGHT_DROP\nRAD_STOP")):
            with self.assertRaises(ValueError,msg=src):
                e.analyse(run().replace(src,dst),1,2,"hold19")
        with self.assertRaises(ValueError):
            e.analyse(run(),1,2,"wet21")
        self.assertEqual(e.centre((747,342),(7,4,2560,1440)),(1502,689))

    def test_eye_only_and_walk(self):
        t=run().replace("RAD_LIGHT","SKIP")
        summary,_=e.analyse(t,1,2,"hold19",True)
        self.assertNotIn("A",summary)
        stats,_=e.analyse(run().replace("eye=1","eye=2",1),1,2,"hold19")
        self.assertFalse(stats["fixed_pose"])

    def test_wire_stripe(self):
        vertical=[1.+(i%5==2) for i in range(25)]
        data=struct.pack(">75e",*(v*4. for v in vertical for _ in range(3))).hex()
        a=e.tile(data,4.,"A")["stripe"]
        b=e.tile(data,4.,"B")["stripe"]
        self.assertAlmostEqual(a["delta"],1.)
        self.assertAlmostEqual(a["flanks"],1.)
        self.assertAlmostEqual(b["delta"],0.)
        self.assertAlmostEqual(e.stripe([float(i//5==2) for i in range(25)],False)["delta"],1.)

    def test_require_stationary_board(self):
        t=run().replace("a=77,340 b=747,342","a=768,365 b=787,247")
        _,rows=e.analyse(t,1,2,"wire")
        self.assertAlmostEqual(rows[1]["A"]["stripe"]["delta"],0.)
        for invalid in (t.replace("eye=1","eye=2",1),t.replace("0,0,1280,720","0,0,1100,720"),
                        t.replace("a=768","a=769"),t.replace("b=787","b=786")):
            with self.assertRaises(ValueError):
                e.analyse(invalid,1,2,"wire")

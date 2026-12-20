"""No game or screenshot files needed."""
from pathlib import Path
import re
import sys
import unittest

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from TestLeadContinuity import fixture
import LeadAfter as trail


def recording(undo=991):
    text = fixture(True,undo=undo)
    for i,(x,y,*_) in trail.SPOTS.items():
        if i:
            text = text.replace(f"xy={700+i},330",f"xy={x},{y}")
            text += f"\nRAD_GPU f=978 key=11 tag=Lead_{i} patch="+"|".join(["0,0,590"]*9)
    for f in range(975,undo):
        text = text.replace(f"RAD_VIEW f={f} ",f"RAD_VIEW f={f} time={f*.04} jitter=0,0 ")
        text += f"\nMOTION_REQUEST frame={f} dt=.04"
    return text+"\nRAD_STOP pending=0"


class Field:
    width = height = 16

    def crop(self,rect):
        x,y,r,b = rect
        data = np.zeros((b-y,r-x,3))
        data[:,:,:] = np.arange(x,r)[None,:,None]*3
        data[:,8-x,0] += 70
        return data


class Trail(unittest.TestCase):
    def test_subpixel_and_linear_background(self):
        red,luma = trail.contrast(Field(),(8.5,8.5,0,1))
        self.assertAlmostEqual(red,70)
        self.assertAlmostEqual(luma,.2126*70)
        self.assertAlmostEqual(trail.contrast(Field(),(9,8,0,1))[0],35)
        with self.assertRaises(ValueError):
            trail.contrast(Field(),(1,1,0,1))

    def test_match_and_time_domains(self):
        a = trail.controls(recording())
        self.assertEqual((a["delete"],a["undo"]),(979,991))
        self.assertEqual(a["submission_ms"][-1],480)
        self.assertEqual(len(a["steps"]),16)
        for k in ("setup","steps","jitter","delete","undo"):
            with self.assertRaises(ValueError):
                trail.compare(a,{**a,k:None})

    def test_fail_closed(self):
        s = recording()
        for bad in (s.replace("f=980 view=1","f=980 view=0"),
                    s.replace("f=979 view=1 yaw=42","f=979 view=1 yaw=47"),
                    s.replace("frame=986 dt","frame=987 dt"),
                    s.replace("RAD_STOP pending=0","RAD_STOP pending=1"),
                    re.sub(r"(f=982 key=11 tag=Lead_17 vertex=48 xy=)717",r"\g<1>719",s),
                    s.replace("xy=684.2768","xy=685.2768"),
                    s.replace("xy=684.2768","uvRequest=1 uvBound=0 xy=684.2768"),
                    s.replace("0,0,590","0,0,591"),
                    s+"\nRAD_POINT f=982 key=11 tag=Lead_18 vertex=48"):
            with self.assertRaises(ValueError):
                trail.controls(bad)

    def test_full_hold(self):
        from RadianceWalk import sequence, check_capture, WINDOW
        from TestExposure import patch
        sequence_before = sequence("RQ03").split(",")
        sequence_after = sequence("RQ03Hold").split(",")
        self.assertEqual([(a,b) for a,b in zip(sequence_before,sequence_after,strict=True) if a!=b],
            [("990:Genesis.BookRoute BenchUndo","1074:Genesis.BookRoute BenchUndo"),
             ("994:Genesis.BookRoute BenchRestored","1078:Genesis.BookRoute BenchRestored")])
        self.assertEqual(WINDOW["RQ03Hold"],(975,100))
        s = recording(1075).replace("jitter=0,0","jitter=0,0 luminance=1 exposure=1")
        for cmd in sequence_after:
            f,action = cmd.split(":",1)
            s += f'\nCsvExecCommand : {action}" [Frame {f}]'
        for f in range(975,1075):
            s += f"\nRAD_WIRE_TSR f={f} key=11 flicker=1 resurrection=1 thin=0"
            s += (f"\nRAD_LIGHT f={f} key=11 pre=1 eye=1,2,3 aim=4,5,6 a=768,365 b=787,247 "
                  f"rgbA={patch(1)} rgbB={patch(1)}")
        def verify(text):
            return check_capture("RQ03Hold",text,(1280,720))
        self.assertEqual(len(verify(s)[0]),100)
        for src,dst in [("Frame 1074","Frame 990"), ("aim=4","aim=5"),
                        ("RAD_LIGHT f=1050","lost f=1050"), ("WIRE_TSR f=1074","WIRE_TSR f=1075"),
                        ("a=768","a=769"), ("MOTION_REQUEST frame=1050","missing")]:
            self.assertIn(src,s)
            with self.assertRaises(ValueError,msg=src):
                verify(s.replace(src,dst,1))

    def test_one_changed_switch(self):
        s = recording()+"\nRAD_LIGHT f=978 key=11"
        for f in range(975,991):
            s += f"\nRAD_WIRE_TSR f={f} key=11 flicker=1 resurrection=1 thin=0"
        a = trail.controls(s)
        self.assertEqual(a["switches"],dict(flicker=1,resurrection=1,thin=0))
        with self.assertRaises(ValueError):
            trail.controls(s.replace("thin=0","thin=1",1))
        with self.assertRaises(ValueError):
            trail.compare(a,trail.controls(recording()))
        with self.assertRaises(ValueError):
            trail.compare(a,trail.controls(s.replace("thin=0","thin=1").replace("flicker=1","flicker=0")))


if __name__=="__main__":
    unittest.main()

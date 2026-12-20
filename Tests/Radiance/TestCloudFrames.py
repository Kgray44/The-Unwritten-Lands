"""Synthetic only. Cover both ledger and screenshot frame indices."""
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Equipment"))
import RadianceWalk as walk


def fixture(old=False, delay=0, edge=0.):
    rows=["GENESIS_CLOUD linked key=Layout_WindControls initial=(R=1,G=1,B=.5,A=.333333)",
          "UPLANDS digest=845b1ddb route=fixture"]
    rows.extend(f'CsvExecCommand : {cmd}" [Frame {f}]' for f,cmd in walk.read(walk.sequence("RQ06")))
    rows.extend(f"RAD_SKY f={f} command={name} baseline={int(old)}" for f,name in walk.SKY)
    x,y,d=6,2,1
    px,py=6*959/24,2*959/24
    for f in range(960,1200):
        ox,oy,od=x,y,d
        event=f-delay
        if event==992:
            d=1.1
        if event==1040:
            angle=math.radians(5)
            x,y=6*math.cos(angle)-2*math.sin(angle),2*math.cos(angle)+6*math.sin(angle)
        if event==1088:
            d=0
        if event==1152:
            x,y,d=6,2,1
        t=f/24
        if not old and (ox,oy,od)!=(x,y,d):
            stamp=t-(1-edge)/24
            rows.append(f"RAD_CLOUD_EDIT now={stamp} old={ox},{oy},{od},{stamp} new={x},{y},{d},{stamp}")
        px,py=(x*t*d,y*t*d) if old else (px+(ox*od*edge+x*d*(1-edge))/24,py+(oy*od*edge+y*d*(1-edge))/24)
        gain=math.sqrt(2)/(t*6.32455532)
        rows.extend([f"MOTION_REQUEST frame={f}",
                     f"MOTION_HOST f={f} view=0 first=0 vx=0 vy=0 yaw=0",
                     f"RAD_VIEW f={f} key=3 primary=0,0,1280,720 output=0,0,1280,720 fov=90 aa=4 hdr=0 blur=0 cut=0 exposure=34",
                     f"RAD_CLOUD_EYE f={f} eye=0,0,10 aim=22,0,0",
                     f"RAD_CLOUD_MID f={f} now={t} travel={t} wind={x},{y} drift={d} read=1 rgba={px*gain:.9g},{py*gain:.9g},.5,.333333"])
        if f%24==1:
            rows.append(f"RAD_METER f={f} key=3 low=-4.5 high=-4.5")
    return "\n".join(rows+["LogExit: Exiting"])


class Frames(unittest.TestCase):
    def check(self,text):
        walk.check_capture("RQ06",text,(1280,720))

    def test_phases(self):
        for old in (True,False):
            for delay in (0,1):
                self.check(fixture(old,delay))

    def test_mid_and_late_edits(self):
        for edge in (.5,1.):
            self.check(fixture(edge=edge))
        with self.assertRaises(ValueError):
            self.check(fixture(edge=1.1))
        with self.assertRaises(ValueError):
            self.check(fixture().replace("old=6,2,1,","old=6,2,0,",1))

    def test_reject(self):
        source=fixture()
        for target,value in (("low=-4.5","low=-3"),("eye=0,0,10","eye=0,0,11"),
                             ("aim=22","aim=10"),("baseline=0","baseline=1"),
                             ("read=1","read=0"),("travel=40.0 ","travel=39.0 "),
                             ("rgba=","rgba=nan,"),("drift=0 ","drift=.1 "),
                             ("exposure=34","exposure=42"),("RAD_CLOUD_MID f=990 ","missing "),
                             ("RAD_METER f=961 ","missing "),("SkyStop","SkyTurn")):
            self.assertIn(target,source)
            with self.assertRaises(ValueError,msg=target):
                self.check(source.replace(target,value,1))
        with self.assertRaises(ValueError):
            self.check(fixture(delay=2))
        with self.assertRaises(ValueError):
            self.check(fixture(True).replace("baseline=1","baseline=0")+"\nRAD_CLOUD_EDIT fixture"*4)

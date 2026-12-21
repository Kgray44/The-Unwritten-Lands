"""Registered camera and weather tests. No renderer or game launch."""
import math
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CanopyDepth as cd


def samples(reverse):
    frame=1100
    lines=["-CanopyWalkLight ",f'CSVEvent "Cmd: Genesis.BookRoute V15CanopyD{"Reverse" if reverse else ""}" ',
           "WOODLAND_SEATS total=8922 missing=0"]
    run={}
    for n in range(4,-1,-1) if reverse else range(5):
        frame+=185
        for b in range(1,7):
            frame+=9
            pitch=88 if b==1 else 24
            yaw=-48 if b==5 else 132
            prefix=f"[{frame%1000:3}]LogTemp: Display: "
            if b in (1,5,6):
                lines.append(prefix+f"LL_CANOPY_LIGHT gt={frame} stamp=7a44f0a524e30890 reverse={int(reverse)} "
                             f"stop={n} vertex={(0,1,3,5,9)[n]} view={b} sole=1,2,3 eye=10,20,30 aim={pitch},{yaw} "
                             f"sun=24,-48,.5357,8 now={frame/24} weather=0,0,.3,0,0,-.2 floor=.1,.2,.3,.4")
                a,t=map(math.radians,(pitch,yaw))
                c,s=math.cos(t),math.sin(t)
                x,z=math.cos(a),math.sin(a)
                ref=dict(sight="1",source=(24,312,.5357),eye="10,20,30",aim=f"{pitch},{yaw},0",
                         c=f"{c*x},{s*x},{z}",u=f"{-s},{c},0",v=f"{-z*c*.5625},{-z*s*.5625},{x*.5625}",
                         jitter="0,0")
                lo=(frame-1)//24*24+1
                for f in (lo,lo+24):
                    ref["RAD_SUN",f]=dict(index="0",pitch="-24",yaw="132",disk=".5357",intensity="8")
                run[frame]=ref,None
            lines.extend([prefix+f"DEEP_VIEW stop={n} view={b} xyz_cm=10,20,30 direction={pitch},{yaw} fov=90",
                          f"RAD_CANOPY f={frame} key=1 sight=1 candidate=0 sim=1 eye=10,20,30 aim={pitch},{yaw},0 jitter=0,0",
                          f"RAD_CANOPY_STATE f={frame} station=Walk visible=1 groups=22 rows=8922"])
    return "\n".join(lines),run


class Solar(unittest.TestCase):
    def read(self,text,run):
        route=cd.crossing_route()
        with patch.object(Path,"read_text",return_value=text),patch.object(cd,"read",return_value=run),\
             patch.object(cd,"crossing_route",return_value=route),patch.object(route,"check_crossing"):
            return cd.crossing("test.log",True,False)

    def test_both_orders_and_rollover(self):
        for reverse in (True,False):
            run=self.read(*samples(reverse))
            self.assertEqual(len(run),15)
            self.assertEqual([v["sight"] for v,_ in run.values()],["0","1","1"]*5)
            self.assertEqual(len({v["station"] for v,_ in run.values()}),15)
            self.assertEqual(next(iter(run.values()))[0]["station"],"DReverse4" if reverse else "D0")

    def test_conditional_denominators(self):
        rows=[dict(mode="zenith25",station=str(i),stand={"class":str(i),"mature":".7"},
                   stock=dict(main=dict(adult=.80)),trial=dict(main=dict(adult=.76))) for i in range(5)]
        rows.append(dict(mode="sight",station="0-toward"))
        rows[1]["rejected"]=["hidden background"]
        groups=cd.distribution(rows,True)
        self.assertEqual(groups["mature"]["scheduled"],2)
        self.assertEqual(groups["mature"]["matched"],1)
        self.assertEqual(groups["mature"]["trial"]["percentMatched"],100)
        self.assertIsNone(groups["mature"]["trial"]["percentScheduled"])
        self.assertIsNone(groups["mixed"]["stock"]["percentMatched"])
        self.assertEqual(groups["evergreen"]["trial"]["percentScheduled"],0)
        self.assertEqual(groups["evergreen"]["stock"]["percentScheduled"],100)
        with self.assertRaises(ValueError):
            cd.distribution(rows[1:],True)

    def test_misregistration(self):
        for old,new in (("view=5 sole","view=6 sole"),("view=6 xyz","view=5 xyz"),
                        ("gt=1294","gt=1293"),("gt=1294","gt=12940"),("floor=.1","floor=nan"),
                        ("weather=0","weather=nan"),("vertex=0","vertex=1"),("reverse=0","reverse=1"),
                        ("-CanopyWalkLight",""),("sun=24,-48","sun=24,-49"),("eye=10","eye=11"),
                        ("LL_CANOPY_LIGHT","OMITTED"),("sole=1","sole=2")):
            with self.subTest(old=old),self.assertRaises(ValueError):
                text,run=samples(False)
                self.read(text.replace(old,new,1),run)

    def test_wrong_projection_or_bearing(self):
        for key,value in (("c","1,0,0"),("aim","24,132,0")):
            text,run=samples(False)
            list(run.values())[1][0][key]=value
            with self.assertRaises(ValueError):
                self.read(text,run)


if __name__=="__main__":
    unittest.main()

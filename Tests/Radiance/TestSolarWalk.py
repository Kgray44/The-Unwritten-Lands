"""Registered camera and weather tests. No renderer or game launch."""
import json
import math
import numpy as np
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

    def test_glade_has_its_own_vertices(self):
        for reverse in (True,False):
            text,run=samples(reverse)
            text=text.replace("V15CanopyD","V15CanopyCheck")
            with self.assertRaises(ValueError):
                self.read(text,run)
            for n,v in enumerate((0,2,5,8,10)):
                text=text.replace(f"stop={n} vertex={(0,1,3,5,9)[n]} ",f"stop={n} vertex={v} ")
            views=self.read(text,run)
            self.assertEqual(next(iter(views.values()))[0]["station"],"CheckReverse4" if reverse else "Check0")

    def test_west_is_a_distinct_holdout(self):
        for reverse in (True,False):
            text,run=samples(reverse)
            text=text.replace("V15CanopyD","V15CanopyWest")
            with self.assertRaises(ValueError):
                self.read(text,run)
            for n,v in enumerate((0,1,2,3,6)):
                text=text.replace(f"stop={n} vertex={(0,1,3,5,9)[n]} ",f"stop={n} vertex={v} ")
            views=self.read(text,run)
            self.assertEqual(next(iter(views.values()))[0]["station"],"WestReverse4" if reverse else "West0")

    def test_bend_is_a_distinct_holdout(self):
        for reverse in (True,False):
            text,run=samples(reverse)
            text=text.replace("V15CanopyD","V15CanopyBend")
            with self.assertRaises(ValueError):
                self.read(text,run)
            for n,v in enumerate((0,1,2,3,4)):
                text=text.replace(f"stop={n} vertex={(0,1,3,5,9)[n]} ",f"stop={n} vertex={v} ")
            views=self.read(text,run)
            self.assertEqual(next(iter(views.values()))[0]["station"],"BendReverse4" if reverse else "Bend0")

    def test_conditional_denominators(self):
        rows=[dict(mode="zenith25",station=str(i),stand={"class":str(i),"mature":".7"},
                   stock=dict(main=dict(adult=.80)),trial=dict(main=dict(adult=.76))) for i in range(5)]
        rows.append(dict(mode="sight",station="0-toward"))
        rows[1]["rejected"]=["hidden background"]
        rows[0]["stock"]["main"]["adult"]=np.float64(.80)
        groups=json.loads(json.dumps(cd.distribution(rows,True),allow_nan=False))
        self.assertEqual(groups["mature"]["scheduled"],2)
        self.assertEqual(groups["mature"]["matched"],1)
        self.assertEqual(groups["mature"]["trial"]["percentMatched"],100)
        self.assertIsNone(groups["mature"]["trial"]["percentScheduled"])
        self.assertIsNone(groups["mixed"]["stock"]["percentMatched"])
        self.assertEqual(groups["evergreen"]["trial"]["percentScheduled"],0)
        self.assertEqual(groups["evergreen"]["stock"]["percentScheduled"],100)
        with self.assertRaises(ValueError):
            cd.distribution(rows[1:],True)

    def test_airborne_control(self):
        enabled="ZEPHYR_CONTROL budget=24 disabled=0 material=M"
        off="ZEPHYR_CONTROL budget=0 disabled=1 material=M"
        self.assertEqual(cd.drift_control(enabled),"ordinary")
        self.assertEqual(cd.drift_control("-ZephyrOff "+off),"disabled")
        for bad in ("",off,enabled+enabled,"-ZephyrOff "+enabled,"-ZephyrOff "+off+off):
            with self.assertRaises(ValueError):
                cd.drift_control(bad)

    def test_region_registration(self):
        route=cd.crossing_route()
        lines=["-LivingCanopyRegions ","CANOPY_REGIONS enabled=1 snapshot=7a44f0a524e30890 total=8922"]
        for n in range(5):
            lines.append("CANOPY_STOP digest=845b1ddb snapshot=7a44f0a524e30890 survey=1 "
                         f"reverse=1 stop={4-n} vertex={4-n} x=56 y=-92 class=1 density=.5 release=.2 "
                         "ground=.2 spruce=.3 mature=.5 young=.4 sapling=.1 opening=0 dated=0 soleClass=1 soleDensity=.4")
            lines.append(f"V15_STOP digest=845b1ddb survey=1 reverse=1 stop={4-n} vertex={4-n} x=56.05 y=-92")
            lines.append(f"V15_VALE digest=845b1ddb parents=7a44f0a524e30890 area=1 stop={4-n}")
        lines.append("LL_CANOPY_FLOOR apply=1 tried=12 read=12 invalid=0 candidate=1 fern_bias=.1 short_bias=.2")
        data="\n".join(lines)
        self.assertEqual(list(cd.stands(data,route,True)),list("43210"))
        route.check_regions(data,True,"local")
        for src,dst in (("x=56.05","x=57"),("mature=.5","mature=.6"),("density=.5","density=nan"),
                        ("stop=4","stop=1"),("class=1","class=8"),("dated=0","dated=1")):
            with self.subTest(src=src),self.assertRaises(ValueError):
                cd.stands(data.replace(src,dst,1),route,True)
        for src,dst in (("apply=1","apply=0"),("read=12","read=11"),("candidate=1","candidate=0"),
                        ("invalid=0","invalid=1"),("V15_VALE","missing")):
            with self.subTest(src=src),self.assertRaises(ValueError):
                route.check_regions(data.replace(src,dst,1),True,"local")

    def test_launch_controls(self):
        route=cd.crossing_route()
        class Built(Exception):
            pass
        with patch.object(Path,"exists",return_value=False),\
             patch.object(route.UnrealLease,"run",side_effect=Built) as launch:
            for letter in ("A","B","C","D","Check","West","Bend"):
                for rev in (False,True):
                    for arm in ("control","local"):
                        with self.assertRaises(Built):
                            route.run("ForestLight170Test","Default",False,crossing=letter,reverse=rev,floor=arm)
                        args=launch.call_args.args[-1]
                        self.assertIn("-WoodlandFloorWitness",args)
                        self.assertIn("-LivingCanopyRegions",args)
                        self.assertEqual("-LivingCanopyFloorControl" in args,arm=="control")
                        self.assertNotIn("-CanopyDepth",args)
                    for arm in ("control","slope"):
                        with self.assertRaises(Built):
                            route.run("ForestLight171Groves","Default",False,crossing=letter,reverse=rev,groves=arm)
                        args=launch.call_args.args[-1]
                        self.assertIn("-LivingCanopyGroves",args)
                        self.assertIn("-LivingCanopyRegions",args)
                        self.assertEqual("-LivingCanopyGrovesControl" in args,arm=="control")
                        self.assertNotIn("-LivingCanopyFloor",args)
                        self.assertNotIn("-WoodlandBankStand",args)
            with patch.object(Path,"read_text",return_value=samples(False)[0]+"\nLogExit: Exiting RAD_STOP pending=0"),\
                 patch.object(route,"check_crossing"):
                for arm in range(5):
                    for hidden in (True,False):
                        with self.assertRaises(Built):
                            route.run("ForestLight170Sun","Default",False,crossing="D",regions=True,
                                      hidden=hidden,living=arm,canopy_wind=True,sun_pair=True,
                                      depth_stops="ForestLight170Base")
                        args=launch.call_args.args[-1]
                        self.assertTrue({"-CanopyWalkLight","-CanopyWind","-CanopySight","-LivingCanopyRegions"}<=set(args))
                        self.assertEqual("-CanopyHidden" in args,hidden)
                        self.assertEqual(set(route.TRIAL_FLAGS.values())&set(args),
                                         {route.TRIAL_FLAGS[arm]} if arm else set())
                        [frames]=[x for x in args if x.startswith("-CanopyDepthFrames=")]
                        self.assertEqual(len(frames.split("+")),15)
            for opts in (dict(groves="slope",living=4),dict(groves="slope",floor="local"),
                         dict(groves="control",depth_stops="ForestLight170Base"),dict(floor="local",living=1),dict(floor="control",sun_pair=True),
                         dict(floor="local",depth_stops="ForestLight170Base"),dict(sun_pair=True,third=True)):
                with self.assertRaises(ValueError):
                    route.run("ForestLight170Bad","Default",False,crossing="D",**opts)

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

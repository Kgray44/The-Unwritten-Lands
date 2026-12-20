import sys
import unittest
from pathlib import Path
from unittest.mock import patch
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CrystalWalk as c


def example():
    lines=["UPLANDS digest=845b1ddb test","WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 test",
           "-Deterministic -fps=60"]
    lines.extend(f'CsvExecCommand : {cmd}" [Frame {i}]' for i,cmd in
                 ((951,"Input.+key W"),(1079,"Input.+key V"),(1619,"Input.-key W")))
    lines.extend(k+" f=1281 sample=1" for k in ("RAD_SUN","RAD_FOG","RAD_CLOUD","RAD_LENS","RAD_METER"))
    for f in range(1279,1285):
        lines.extend([f"MOTION_HOST f={f} first=1 view=0 saved=-1 reduced=0 requested=0 trial=1 weight=1 vx=430 vy=0 yaw=0",
                      f"RAD_VIEW f={f} key=1 output=0,0,1600,900 secondary=1600,900 target=1600,900 primary=0,0,1600,900 "
                      "crop=1 overscan=1 dynamic=1 aa=4 historyPct=200 historySamples=16 mode=2 dpi=1 "
                      "hdr=0 hdrTarget=0 time=1 cut=0 blur=0 blurShow=1 blurQuality=4 blurMax=2 fov=90 "
                      "focus=0 dofShow=0 dofQuality=0 jitter=0,0 evBias=.5 exposure=21",
                      f"RAD_BUFFER f={f} size=1600,900 time={f*.175:.6f}",
                      f"RAD_CRYSTAL f={f} key=1 sim={f/60.:.8f} dt=.016666667 dyn=0 eye=0,0,0 aim=0,0,0 "
                      "clamp=4 speed=1 quality=3 flicker=1 thin=0 resurrect=0 fog=1 weight=.9"])
        if 1280<=f<1284:
            lines.extend([f'CsvExecCommand : Shot" [Frame {f-1}]',
                          f'[{f%1000}]LogCore: Display: Tracing Screenshot "ScreenShot{f-1280:05d}" taken with size: 1600 x 900'])
            for tag,(x,y) in c.SITES["walk"].items():
                lines.extend([f"RAD_SITE f={f} key=1 tag={tag} pre={x},{y} ref={x},{y}",
                              f"RAD_GPU f={f} key=1 tag={tag} patch="+"|".join(["32767,32767,380"]*9)])
    return "\n".join(lines+["RAD_STOP pending=0","LogExit: Exiting."])


def fixture(s):
    with patch.object(Path,"read_text",return_value=s),patch.object(Path,"glob",return_value=list(range(4))):
        return c.Sequence(Path("."),"Fixture",60)


class Image:
    format="PNG"
    mode="RGB"
    size=(1600,900)
    def __enter__(self):
        return self
    def __exit__(self,*_):
        pass
    def __array__(self,dtype=None,copy=None):
        return np.broadcast_to(np.uint8(80),(900,1600,3))


class Walk(unittest.TestCase):
    def test_windows(self):
        plan=c.events(60)
        self.assertEqual(plan.count(":Shot"),162)
        self.assertIn("1619:Input.-key W,1619:Shot",plan)
        self.assertEqual([len(x) for x in c.runs([1,2,4,6,7,8])],[2,1,3])

    def test_read(self):
        clip=fixture(example())
        with patch.object(c.Image,"open",return_value=Image()):
            rows=list(clip.frames())
        self.assertEqual(len(rows),12)
        self.assertEqual(len(rows[0]),len(c.COLUMNS))
        last=dict(zip(c.COLUMNS,rows[-1]))
        self.assertAlmostEqual(last["playback_s"],.05)
        self.assertAlmostEqual(last["wall_delta_s"],.175)
        self.assertAlmostEqual(float(last["delta_s"]),1/60)
        self.assertEqual((last["gpuX"],last["gpuY"]),(0,0))
        self.assertEqual(last["edge90"],0)

    def test_wrong_clock_and_sites(self):
        for old,new in (("dt=.016666667","dt=.04"),("dyn=0","dyn=1"),("key=1 sim","key=2 sim"),
                        ("primary=0,0,1600,900","primary=0,0,1336,751"),
                        ("f=1282 key=1 sim","f=1283 key=1 sim"),("pre=571,732","pre=571,700"),
                        ("RAD_GPU","missing"),("RAD_SITE","missing"),("cut=0","cut=1")):
            with self.subTest(old=old),self.assertRaises(ValueError),patch.object(c.Image,"open",return_value=Image()):
                list(fixture(example().replace(old,new)).frames())
        with self.assertRaises(ValueError):
            fixture("\n".join(line.replace("aa=4","aa=2") if "f=1282 key=1 output" in line else line
                              for line in example().splitlines()))

    def test_axis(self):
        a=fixture(example())
        b=fixture(example().replace("clamp=4","clamp=2"))
        c.paired(a,b,"tsr")
        with self.assertRaises(ValueError):
            c.paired(a,b,"fog")
        b.clock[1280]["weight"]=".7"
        with self.assertRaises(ValueError):
            c.paired(a,b,"tsr")

    def test_clear_and_occlusion(self):
        view=dict(output="0,0,1600,900",primary="0,0,1336,751",jitter="-.00018713,.00073975")
        self.assertEqual(c.projected((571,732),view)[0],(477,610))
        data=dict(patch="|".join(["0,0,20"]*9))
        self.assertEqual(c.velocity(data,view),(20,None,None))
        data=dict(patch="|".join(["32767,32767,-1"]*9))
        self.assertEqual(c.velocity(data,view),(None,None,None))


if __name__=="__main__":
    unittest.main()

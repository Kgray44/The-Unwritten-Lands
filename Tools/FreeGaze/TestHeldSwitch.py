"""Exercise the held-switch reader with generated records only."""
import unittest
from HeldSwitchReport import inspect


def witness():
    rows=["LogInit: Command Line: -GazeHeldSwitch -FreeGaze -GazeProbe -WaymarkTest -RenderOffscreen -unattended -Deterministic -benchmark -fps=60",
          "GENESIS_ISLAND digest=84a44bd3"]
    targets=[(0,0.),(43,44.1),(70,63.7),(114,44.1),(131,44.1),(174,0.),(203,0.),
             (249,-159.25),(289,-82.),(303,-82.),(349,0.),(381,29.4),(389,29.4),(432,0.),(479,0.)]
    def yaw(i):
        for (a,l),(b,r) in zip(targets,targets[1:]):
            if a<=i<=b:
                return l+(r-l)*(i-a)/(b-a)
    for i in range(480):
        switch=sum(i>v for v in (44,86,120,178,250,292,370,382))%2
        rows.append(f"GAZE_SWITCH_VIEW {i} {switch} {yaw(i):.4f} {int(i>445)*7} 0 100 {5*i} 0")
        if i in (46,54,96,108,137,253,263,310,384,395):
            alt=int(12<i<=132 or 210<i<=304 or 350<i<=391)
            rows.extend([f"GAZE_SWITCH_PREVIEW eye=0.5 yaw={yaw(i+6):.4f} alt={alt} balance=0.0","GAZE_PROBE heldSwitch PASS"])
        for j,v in enumerate((44,86,120,178,250,292,370,382)):
            if i==v-2:
                rows.append("GAZE_PROBE viewDown PASS")
            if i==v:
                rows.extend(["GAZE_PROBE viewUp PASS",f"GENESIS_VIEW first={1-j%2} pawn=Walker"])
        edge={4:"walkDown",410:"walkUp",12:"lookDown",132:"lookUp",210:"lookDown",
              304:"lookUp",350:"lookDown",391:"lookUp"}.get(i)
        if edge:
            rows.append(f"GAZE_PROBE {edge} PASS")
        if i%2==0:
            rows.append(f'[{(965+i)%1000:3}]LogCore: Display: Tracing Screenshot "ScreenShot{1500+i//2}" taken with size: 1014 x 550')
    rows.extend(["GAZE_SWITCH PASS frame=479","Log file closed,"])
    return "\n".join(rows).replace("-benchmark","-GazeFilm -benchmark")


class Held(unittest.TestCase):
    def test_combined(self):
        data=witness()
        self.assertEqual(inspect(data)["travel_cm"],2395.)
        without="\n".join(x for x in data.splitlines() if "Screenshot" not in x).replace("-GazeFilm ","")
        self.assertIsNone(inspect(without)["frames"])
        for a,b in (("ScreenShot1501","ScreenShot1503"),("eye=0.5","eye=1.0"),
                    ("yaw=","yaw=10"),(" 0 0 100"," 1 1 100"),("VIEW 210 ","VIEW 211 "),
                    ("PASS frame=479","PASS frame=478"),("heldSwitch PASS","heldSwitch FAIL"),
                    ("VIEW 46 1","VIEW 46 0"),(" 7 0 100 2395"," 0 0 100 2395"),
                    ("viewUp PASS","missing"),("pawn=Walker","pawn=Different"),
                    ("lookDown PASS","walkDown PASS"),("alt=1","alt=0"),("balance=0.0","balance=-0.2"),
                    ("100 320 0","100 315 0"),("100 215 0","100 215 2")):
            self.assertIn(a,data)
            with self.subTest(a=a),self.assertRaises(ValueError):
                inspect(data.replace(a,b,1))

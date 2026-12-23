"""Offline rejection checks for the Windward overhead-turn fixture."""
import unittest
import math
from CrownReport import DISTANCES, match, parse


def route(mode, vertical=False):
    lines=["GENESIS_ISLAND digest=84a44bd3 seed=private", "GAZE_PROBE "+mode+" PASS"]
    for i in range(720):
        lines.append(f"GAZE_STEP {i} "+" ".join(map(str,
              [10,20,30,0,0,0,1,-75.,22.,0,90.,-85.,0.,360.,90.,i/60,0.,0.,0.])))
    if mode=="trail":
        lines+=["GAZE_PROBE trailAhead PASS"]*3
    lines.append("GAZE_FIR SM_FirNanite 89 20 45 -87 0 0 0 1 1 1 1")
    for i,d in enumerate(DISTANCES):
        if vertical:
            lines.append(f"GAZE_CROWN_VERTICAL leg={i} shift={(d-325)*math.sin(math.radians(75.)):.4f}")
        lines.append(f"GAZE_PROBE crown{325 if vertical else d} PASS")
        for k in range(9):
            lines.append(f"GAZE_CROWN {i} {56+k*3} {d} {22-k*11} 0 0 {45+d*.9659258:.4f}")
    for i in range(108):
        lines.append(f'Tracing Screenshot "ScreenShot{i:05}" taken with size: 1014 x 550')
    lines+=["GAZE_STEPS PASS mode="+mode+" frames=1260 shots=108","Log file closed,"]
    return "\n".join(lines)


class CrownTest(unittest.TestCase):
    def test_both(self):
        a,b=route("trail"),route("rigid")
        self.assertEqual(match(parse(a),parse(b))["player_error"],0.)
        for bad in (a,b.replace("84a44bd3","43eb7ebb"),b.replace("-87 0","-80 0"),
                    b.replace("STEP 30 10","STEP 30 11")):
            with self.assertRaises(ValueError):
                match(parse(a),parse(bad))

    def test_mask_keeps_camera_and_pose(self):
        markers=("prepared","bound","frame=666 amount=1.0","frame=1170 amount=0.0","restored")
        text=route("trail")
        trial=text+"".join("\nGAZE_NEEDLES "+m for m in markers)
        self.assertEqual(match(parse(trial),parse(text))["player_error"],0.)
        for bad in (trial.replace("restored",""),trial.replace("1170","1169"),trial+"\nFailed to compile Material"):
            with self.assertRaises(ValueError):
                parse(bad)
        for bad in (trial,route("rigid"),text.replace("STEP 222 10","STEP 222 11"),
                    text.replace("CROWN 1 56 270 22 0","CROWN 1 56 270 22 1")):
            with self.assertRaises(ValueError):
                match(parse(trial),parse(bad))

    def test_vertical(self):
        height=route("trail",True)
        self.assertTrue(parse(height)["vertical"])
        self.assertEqual(match(parse(height),parse(route("rigid")))["yaw_error"],0.)
        for bad in (height.replace("leg=2","leg=1"),height.replace("shift=-","shift="),
                    height.replace("CROWN 1 56 270 22 0 0","CROWN 1 56 270 22 0 2")):
            with self.assertRaises(ValueError):
                parse(bad)

    def test_reject_incomplete(self):
        text=route("trail")
        for old,new in (("CROWN 2 56 225","CROWN 2 56 190"),("CROWN 3 56 190 22","CROWN 3 56 190 24"),
                        ("CROWN 5 56 325 22 0","CROWN 5 56 325 22 12"),
                        ("crown150 PASS","crown150 FAIL"),("ScreenShot00030","ScreenShot00031"),
                        ("SM_FirNanite 89 20","SM_FirNanite 89 nan"),("STEP 711 10","STEP 711 9")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse(text.replace(old,new))

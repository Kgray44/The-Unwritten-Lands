"""Offline rejection checks for the Windward overhead-turn fixture."""
import unittest
from CrownReport import DISTANCES, match, parse


def route(mode):
    lines=["GENESIS_ISLAND digest=84a44bd3 seed=private", "GAZE_PROBE "+mode+" PASS"]
    for i in range(720):
        lines.append(f"GAZE_STEP {i} "+" ".join(map(str,
              [10,20,30,0,0,0,1,-75.,22.,0,90.,-85.,0.,360.,90.,i/60,0.,0.,0.])))
    if mode=="trail":
        lines+=["GAZE_PROBE trailAhead PASS"]*3
    lines.append("GAZE_FIR SM_FirNanite 89 20 45 -87 0 0 0 1 1 1 1")
    for i,d in enumerate(DISTANCES):
        lines.append(f"GAZE_PROBE crown{d} PASS")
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

    def test_reject_incomplete(self):
        text=route("trail")
        for old,new in (("CROWN 2 56 225","CROWN 2 56 190"),("CROWN 3 56 190 22","CROWN 3 56 190 24"),
                        ("CROWN 5 56 325 22 0","CROWN 5 56 325 22 12"),
                        ("crown150 PASS","crown150 FAIL"),("ScreenShot00030","ScreenShot00031"),
                        ("SM_FirNanite 89 20","SM_FirNanite 89 nan"),("STEP 711 10","STEP 711 9")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse(text.replace(old,new))

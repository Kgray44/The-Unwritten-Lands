"""Synthetic validation of the offline motion report, not Unreal evidence."""
import math
import unittest
from StepReport import compare


def example(mode):
    trial = mode=="natural"
    lines = ["GENESIS_ISLAND digest=84a44bd3 ok", "GAZE_PROBE "+mode+" PASS"]
    for t in range(720):
        s = math.sin(.15*t)
        airborne = 402<t<460
        down = 688<=t
        yaw = 0 if t<637 else min(t-637,23)*2-3*max(0,t-689)
        walk = 160<t<485
        row = [0,0,0, 760 if 340<t<485 else 400*int(walk),400*int(535<t<610),0,
               int(not airborne),-75 if down else -6,yaw,0,90,30 if down else 14,
               .5*s if walk and trial else 0,64+.15*s if trial else 64,
               yaw,t/60,0,10*s,-10*s]
        lines.append(f"GAZE_STEP {t} "+" ".join(map(str,row)))
    lines += [f"GAZE_STEPS PASS mode={mode} frames=720 shots=0","Log file closed,"]
    return "\n".join(lines)


class Steps(unittest.TestCase):
    def test_controls(self):
        self.assertEqual(compare(example("steady"),example("natural"))["landing_frame"],460)

    def test_reject_false_pass(self):
        a,b=example("steady"),example("natural")
        for broken in (a.replace("steady","natural"),b.replace("natural PASS","natural FAIL"),
                       b.replace("STEP 58 ","STEP 59 "),b.replace("84a44bd3","84a44bd4"),
                       b.replace("STEP 21 0 ","STEP 21 10 "),b.replace(" 90 "," 65 "),
                       b.replace("STEP 51 0 ","STEP 51 nan ")):
            with self.assertRaises(ValueError):
                compare(a,broken)

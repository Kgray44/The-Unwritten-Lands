"""Negative controls only. Actual Windward sessions are still required."""
import unittest
from CrossingReport import compare


def session(shift):
    lines=["LogInit: Command Line: -GazeCrossing -FreeGaze -WaymarkTest -fps=60 -benchmark "
           "-Deterministic -RenderOffscreen -WayfinderSkipFront","GENESIS_ISLAND digest=84a44bd3"]
    for i in range(50,541):
        x=shift if 300<=i<308 else 0
        lines.append(f"GAZE_CROSS_SAMPLE {i} 0 {-i*6} 1 0 {x} 1 1 -39 0")
        if i in (80,300,390):
            wet=int(i==300)
            lines.append(f"GAZE_CROSS_PLANT {i} 0 {wet} {wet*17} 0")
    return "\n".join(lines+["GAZE_CROSS PASS frame=540 wet=1 shots=0","Log file closed,"])


class Wading(unittest.TestCase):
    def test_response(self):
        self.assertEqual(compare(session(0),session(.4))["shift_cm"],[0.,.4])

    def test_incomplete_or_unrelated(self):
        a,b=session(0),session(.4)
        for change in (a,session(-.4),session(2),b.replace(" 0 1 17"," 1 1 17"),
                       b.replace("SAMPLE 408","SAMPLE 308"),b.replace("-39","-38",1),
                       b.replace(" 0 1 1 -39"," .4 1 1 -39",1),b.replace("wet=1","wet=0"),
                       b.replace("84a44bd3","00000000"),b.replace("Log file closed,","")):
            with self.assertRaises(ValueError):
                compare(a,change)

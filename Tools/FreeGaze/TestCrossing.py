"""Negative controls only. Actual Windward sessions are still required."""
import unittest
from CrossingReport import compare


def session(shift,control=False):
    lines=["LogInit: Command Line: -GazeCrossing -FreeGaze -WaymarkTest -fps=60 -benchmark "
           "-Deterministic -RenderOffscreen -WayfinderSkipFront -GazeProbe"+
           (" -GazeStepControl" if control else ""),"GENESIS_ISLAND digest=84a44bd3",
           "GAZE_PROBE "+("stepControl" if control else "stepLive")+" PASS"]
    for i in range(50,541):
        x=shift if 300<=i<308 else 0
        lines.append(f"GAZE_CROSS_SAMPLE {i} 0 {-i*6} 1 0 {x} 1 1 -39 0")
        if i in (80,300,390):
            wet=int(i==300)
            lines.append(f"GAZE_CROSS_PLANT {i} 0 {wet} {wet*17} 0")
    return "\n".join(lines+["GAZE_CROSS PASS frame=540 wet=1 shots=0","Log file closed,"])


class Wading(unittest.TestCase):
    def test_response(self):
        self.assertEqual(compare(session(0,True),session(.4))["shift_cm"],[0.,.4])

    def test_simultaneous_feet(self):
        def both(text,extra="1 1 18"):
            return text.replace("GAZE_CROSS_PLANT 300",f"GAZE_CROSS_PLANT 300 {extra} 0\nGAZE_CROSS_PLANT 300").replace("wet=1","wet=2")
        a,b=session(0,True),session(.4)
        out=compare(both(a),both(b))
        self.assertEqual((out["steps"],out["support_ticks"],out["isolated"]),(4,3,1))
        with self.assertRaises(ValueError):
            compare(both(a,"0 1 18"),both(b,"0 1 18"))
        with self.assertRaises(ValueError):
            compare(both(a),both(session(-.4)))

    def test_each_deep_step(self):
        def second(text):
            return text.replace("GAZE_CROSS_SAMPLE 331","GAZE_CROSS_PLANT 330 1 1 17 1\nGAZE_CROSS_SAMPLE 331").replace("wet=1","wet=2")
        a,b=second(session(0,True)),second(session(.4))
        with self.assertRaises(ValueError):
            compare(a,b)
        for shift in (".3","-.3"):
            moved=b.replace("330 0 -1980 1 0 0 ",f"330 0 -1980 1 0 {shift} ")
            if shift==".3":
                with self.assertRaises(ValueError):
                    compare(a,moved)
            else:
                self.assertEqual(compare(a,moved)["isolated"],2)

    def test_incomplete_or_unrelated(self):
        a,b=session(0,True),session(.4)
        for change in (a,session(0),b.replace("stepLive","stepControl"),session(-.4),session(2),b.replace(" 0 1 17"," 1 1 17"),
                       b.replace("SAMPLE 408","SAMPLE 308"),b.replace("-39","-38",1),
                       b.replace(" 0 1 1 -39"," .4 1 1 -39",1),b.replace("wet=1","wet=0"),
                       b.replace("84a44bd3","00000000"),b.replace("Log file closed,","")):
            with self.assertRaises(ValueError):
                compare(a,change)

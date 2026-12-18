"""Parser controls only. The two real Windward sessions remain mandatory."""
import unittest
from GlanceReport import compare


def trial(reference=False):
    trace=["LogInit: Command Line: -FreeGaze -GazeGlance -GazeProbe -benchmark -fps=60 -Deterministic"+
           (" -GazeAhead" if reference else ""),"GENESIS_ISLAND digest=84a44bd3"]
    def turn(f):
        if reference:
            return 0.
        for begin,end,sign in ((90,146,1.),(218,273,-1.)):
            if begin<f<=end+22:
                return sign*max(0.,min(2.45*(f-begin),82.,82.-4.*(f-end)))
        return 0.
    for f in range(50,410):
        trace.append(f"GAZE_GLANCE_SAMPLE {f} {f*4} 0 0 400 0 0 0 {turn(f):.4f}")
        trace.append(f"GAZE_GLANCE_BODY {f} 4 9 15 20")
        if f in (121,140,149,249,265,276):
            valid=not reference and f in (121,140,249,265)
            pitch=-45. if valid and f in (140,265) else 0.
            if f in (140,265):
                trace.append(f"GAZE_GLANCE_DOWN {f} {pitch+.5:.4f}")
            trace.append(f"GAZE_GLANCE_HELD valid={int(valid)} yaw={turn(f) if valid else 0.:.4f} pitch={pitch:.4f}")
            trace.extend([f"GAZE_GLANCE_AHEAD yaw={turn(f+6):.4f} pitch=0.0000",
                          "GAZE_PROBE glanceAhead PASS"])
    trace+= [f"GAZE_GLANCE PASS ahead={int(reference)} frame=409 shots=0","Log file closed,"]
    return "\n".join(trace)


class WalkingGlance(unittest.TestCase):
    def test_checked_route(self):
        self.assertEqual(compare(trial(True),trial())['turns'],(82.,-82.))

    def test_voluntary_observation(self):
        a,b=trial(True),trial()
        wrapped=b.replace("0 400 0 0 0 ","0 400 0 0 360 ")
        self.assertEqual(compare(a.replace("0 400 0 0 0 ","0 400 0 0 360 "),wrapped)["samples"],360)
        for bad in (b.replace("valid=1","valid=0",1),b.replace("valid=0","valid=1",1),
                    b.replace("pitch=0.0000","pitch=0.4000",1),b.replace("GLANCE_HELD","MISSING",1),
                    b.replace("pitch=-45.","pitch=0.",1),b.replace("DOWN 265","DOWN 140"),
                    b.replace("HELD valid=1 yaw=-82.","HELD valid=1 yaw=82.")):
            with self.assertRaises(ValueError):
                compare(a,bad)

    def test_rejections(self):
        a,b=trial(True),trial()
        for old,new in (("SAMPLE 150 600","SAMPLE 150 601"),("SAMPLE 141","SAMPLE 140"),
                        ("BODY 141","BODY 140"),("BODY 141 4","BODY 141 10"),
                        ("BODY 140 4 9","BODY 140 4 nan"),("BODY 140 4 9 15","BODY 140 4 9 0"),
                        ("yaw=46.0000","yaw=80.0000"),("78.0000","17.0000"),
                        ("pitch=0.0000","x=123"),("0 400 0","0 450 0"),
                        ("-GazeProbe","-GazeProbe -GazeAhead"),("glanceAhead PASS","glanceAhead FAIL"),
                        ("shots=0","shots=90"),("Log file closed,","")):
            with self.subTest(token=old):
                assert old in b
                with self.assertRaises(ValueError):
                    compare(a,b.replace(old,new,1))

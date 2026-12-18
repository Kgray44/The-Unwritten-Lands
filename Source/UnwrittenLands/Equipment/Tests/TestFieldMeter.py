"""Synthetic checks of the delayed luminance study. No scene calibration."""
import contextlib
import io
import math
import unittest
from CheckFieldMeter import check, proposal, FACES


def fixture():
    log = "FIELD_WALK PASS\n"
    for i,ev in enumerate((-5.,0.,4.,8.,15.,19.)):
        if i:
            log+=f"FIELD_FACE {i-1} {FACES[i-1]}\n"
        log+=f"FIELD_METER frame={i} method=0 average={.18*2**ev:.9f} exposure=1 max=1 reference={ev:.6f}\n"
        for mode in range(1,5):
            f,t,iso=proposal(mode,ev)
            error=ev-math.log2(f*f/t*100./iso)
            log+=f"FIELD_PROPOSAL frame={i} mode={mode} iris={f:.8f} seconds={t:.10f} iso={iso:.6f} residual={error:.6f}\n"
        if i:
            log+=f'FIELD_INPUT +LeftMouseButton shift=0\nTracing Screenshot "ScreenShot{i}" taken\nFIELD_PRINT ok=1 size=1x1\n'
    return log+"FIELD_FACES PASS\n"


class TestMeter(unittest.TestCase):
    def test_synthetic(self):
        log=fixture()
        with contextlib.redirect_stdout(io.StringIO()):
            check(log)
        for i in range(1,6):
            missing="\n".join(line for line in log.splitlines() if f"frame={i} " not in line)
            with self.assertRaises(AssertionError):
                check(missing)
        self.assertEqual(proposal(1,8.),(4.,1./64.,400.))
        self.assertEqual(proposal(4,0.),(1.8,100.*1.8**2/12800.,12800.))
        for a,b in (("mode=4","mode=3"),("max=1","max=2"),("iso=400.","iso=200."),
                    ("mode=3","mode=0"),("PASS","FAIL"),("iris=4.","iris=5."),
                    ("FIELD_FACE 3","FIELD_FACE 2"),("FIELD_PRINT ok=1","FIELD_PRINT ok=0"),
                    ("ScreenShot4","ScreenShot2"),("FIELD_FACES PASS",""),
                    ("FIELD_FACE 1 Golden Coast\n","")):
            self.assertIn(a,log)
            with self.assertRaises((AssertionError,ValueError)):
                check(log.replace(a,b))


if __name__=="__main__":
    unittest.main()

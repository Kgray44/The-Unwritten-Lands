"""Synthetic checks of the delayed luminance study. No scene calibration."""
import contextlib
import io
import math
import unittest
from CheckFieldMeter import check, proposal


def fixture():
    log = "FIELD_WALK PASS\n"
    for i,ev in enumerate((-5.,0.,4.,8.,15.,19.)):
        log+=f"FIELD_METER frame={i} method=0 average={.18*2**ev:.9f} exposure=1 max=1 reference={ev:.6f}\n"
        for mode in range(1,5):
            f,t,iso=proposal(mode,ev)
            error=ev-math.log2(f*f/t*100./iso)
            log+=f"FIELD_PROPOSAL frame={i} mode={mode} iris={f:.8f} seconds={t:.10f} iso={iso:.6f} residual={error:.6f}\n"
    return log


class TestMeter(unittest.TestCase):
    def test_synthetic(self):
        log=fixture()
        with contextlib.redirect_stdout(io.StringIO()):
            check(log)
        self.assertEqual(proposal(1,8.),(4.,1./64.,400.))
        self.assertEqual(proposal(4,0.),(1.8,100.*1.8**2/12800.,12800.))
        for a,b in (("mode=4","mode=3"),("max=1","max=2"),("iso=400.","iso=200."),
                    ("mode=3","mode=0"),("PASS","FAIL"),("iris=4.","iris=5.")):
            self.assertIn(a,log)
            with self.assertRaises((AssertionError,ValueError)):
                check(log.replace(a,b))


if __name__=="__main__":
    unittest.main()

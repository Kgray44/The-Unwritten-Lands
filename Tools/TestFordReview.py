import math
import unittest
from FordReview import check


def turn():
    rows=["GENESIS_FORD +W t=6"]
    angle=0.
    for i in range(25):
        d=int(6<=i<16)
        target=math.pi/4 if d else 0.
        angle=target+(angle-target)*math.exp(-1./3.6)
        strength=math.sqrt(1+d)
        rows.append(f"GENESIS_STEER axes=1,{d} direction={math.cos(angle):.4f},{math.sin(angle):.4f} "
                    f"strength={strength:.3f} result={strength:.3f}")
    return "\n".join(rows)+"\nGENESIS_FORD -W t=6.4\n"


class FordReview(unittest.TestCase):
    def setUp(self):
        self.log=("GENESIS_FORD idle t=5\n"*3+turn())*2+"GENESIS_FORD dry legs=0\n" \
                 "GENESIS_FORD continuous=3574 peak_rad=0.168335\nGENESIS_CONTACT_SURVEY PASS"

    def test_both_arcs(self):
        self.assertIn("PASS",check(self.log))

    def test_check_release_frame(self):
        last=next(row for row in reversed(self.log.splitlines()) if "axes=1,1" in row)
        gap="GENESIS_AXIS_GAP held=0,0 pending=1.000,1.000 chord=1"
        held=last.replace("axes=1,1","axes=0,0")
        raw="GENESIS_STEER axes=0,0 direction=0.7071,0.7071 strength=1.414 result=1.414"
        trace=self.log.replace(last,"\n".join([last,gap,held]))
        self.assertIn("PASS",check(trace))
        for wrong in ("",raw):
            with self.assertRaises(ValueError):
                check(trace.replace(held,wrong))

    def test_reject_regressions(self):
        rows=self.log.splitlines()
        rows[20]=rows[4]
        for trace in ("\n".join(rows),self.log.replace("result=1.414","result=1.0"),
                      self.log.replace("0.168335","5.42"),self.log.replace("3574","4"),
                      self.log.replace("GENESIS_FORD dry",""),self.log.replace(" PASS"," FAIL")):
            with self.assertRaises(ValueError):
                check(trace)

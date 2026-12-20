from pathlib import Path
import math
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CloudEdits as check


def fixture(active=True,legacy=False,advance=0):
    # The two batches restore all controls at their original edit instant.
    # Every corrected prediction in each must equal that batch's starting RG.
    f = check.f32
    x = complex(6,2)
    base = x*(1.+.5/abs(x))
    rotated = base*complex(math.cos(math.pi/36.),math.sin(math.pi/36.))
    one = (f(2.1),7)
    two = (f(one[0]+f(.1)),7)
    three = (two[0],8)
    a,b,c = (120.,121.,120.5) if active else (100.,100.,100.)
    front = [(x,1.,a,one),(x,f(1.1),a,one),(x,f(1.1),b,two),(x,f(1.1),c,three),(x,1.,a,one)]
    air = [(w,1.,a+advance,one) for w in (x,base,rotated,x)]
    rows=["GENESIS_CLOUD linked key=Layout_WindControls initial=(R=1.000000,G=1.000000,B=0.500000,A=0.333333)"]
    def vector(x,d,t,_):
        return f"{x.real:.15g},{x.imag:.15g},{d:.15g},{t:.15g}"
    for batch,now in ((front,100.),(air,100.+advance)):
        anchor = x*batch[0][2]
        predicted = anchor*math.sqrt(2)/(now*6.32455532)
        for old,new in zip(batch,batch[1:]):
            offset = anchor-new[0]*(new[1]*new[2])
            row = (f"RAD_CLOUD_EDIT time={now:.12g} now={now:.12g} old={vector(*old)} new={vector(*new)} "
                   f"offset={offset.real:.15g},{offset.imag:.15g} length={math.sqrt(2):.12g} "
                   f"predictedRG={f(predicted.real):.9g},{f(predicted.imag):.9g}")
            if not legacy:
                row += (f" oldFront={old[-1][0]:.9g},{old[-1][1]:.9g}"
                        f" newFront={new[-1][0]:.9g},{new[-1][1]:.9g}")
            rows.append(row)
    return rows+["WAYFINDER PASS tuning and timeout","LogExit: Exiting."]


def read(rows,legacy=False):
    return check.analyse("\n".join(rows),legacy)


class Edits(unittest.TestCase):
    def test_seven_controls_and_held_profile(self):
        for advance in (0,2):
            for active in (False,True):
                out=read(fixture(active,advance=advance))
                self.assertEqual(out["travel_sensitive"],["multiplier","rise"] if active else [])
                self.assertEqual([x["step"] for x in out["edits"]],list(check.STEPS))
                self.assertLess(out["max_phase_error_s"],1.e-9)
                self.assertLess(out["max_prediction_error_s"],.00002)

    def test_missing_or_ambiguous(self):
        r=fixture()
        for rows in (r[:-1],r[1:],r[:1]+r[2:],r[:2]+r[1:],r+[r[0]],r+[r[-2]],r+["WAYFINDER FAIL"],
                     r[:2]+r[3:4]+r[2:3]+r[4:],r[:3]+fixture(legacy=True)[3:4]+r[4:]):
            with self.assertRaises(ValueError):
                read(rows)
        with self.assertRaises(ValueError):
            read(fixture(legacy=True))
        self.assertFalse(read(fixture(legacy=True),True)["front_fields"])

    def test_reject_semantic_corruptions(self):
        for i,k,v in ((1,"new","6,2,1,120"),(1,"offset","0,0"),(2,"offset","0,0"),
                      (3,"newFront","2.2,7"),(4,"offset","0,.001"),(4,"new","6,2,1,121"),
                      (5,"new","7,2,1,120"),(6,"old","6,2,1,120"),(6,"new","6,-2,1,120"),
                      (6,"predictedRG","1,1"),(7,"new","6,2.01,1,120"),(7,"length","1"),
                      (2,"time","101"),(5,"now","99"),(3,"predictedRG","nan,1")):
            rows=fixture()
            rows[i]=" ".join(k+"="+v if s.startswith(k+"=") else s for s in rows[i].split())
            with self.assertRaises(ValueError,msg=(i,k)):
                read(rows)
        for extra in (" oldFront=1,2"," now=100"," invalid"):
            rows=fixture()
            rows[1]+=extra
            with self.assertRaises(ValueError):
                read(rows)

    def test_noop_front_rows_are_distinguishable(self):
        r=fixture(False)
        r[2],r[3]=r[3],r[2]
        with self.assertRaises(ValueError):
            read(r)


if __name__=="__main__":
    unittest.main()

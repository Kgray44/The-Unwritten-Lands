"""Synthetic failures in the matched camera route. No Unreal launch."""
import math
import unittest
from TestSteps import example
from FeelReport import observed, compare_feel, check_inspection


def generate(mode):
    lines=example("steady").replace("steady",mode).splitlines()
    values=[]
    for i in range(720):
        row=list(map(float,lines[i+2].split()[2:]))
        lines.append(f"GAZE_CONTROL {i} {row[7]} {row[8]}")
        if mode in ("natural","full"):
            k=1 if mode=="natural" else 2
            row[12]=.9*k*math.sin(.15*i) if 160<i<485 else 0.
            row[13]+=k*(.35*math.sin(.15*i)-2*int(460<=i<468))
            row[7]+=k*(.07*math.sin(.15*i)-.55*int(460<=i<468)) if i<250 or i>330 else 0.
        elif mode=="trail":
            row[11]-=10 if 160<i<340 else 28 if 340<=i<500 else 6 if 500<=i<520 else 0
            if 637<=i<=664:
                row[12]+=6
            if i in (650,656,662):
                values.append("GAZE_TRAIL_AHEAD "+" ".join(str(row[j]+row[j+11]) for j in range(3)))
                values.append("GAZE_PROBE trailAhead PASS")
        lines[i+2]=f"GAZE_STEP {i} "+" ".join(map(str,row))
    return "\n".join(lines+values)


class TestFeel(unittest.TestCase):
    def test_match(self):
        logs=[example("natural")]+[generate(m) for m in ("steady","natural","full","rigid","trail")]
        self.assertEqual(compare_feel(*logs)["movement_or_control_error"],0)
        with self.assertRaises(ValueError):
            compare_feel(*logs[:-1],logs[-1].replace("TRAIL_AHEAD ","TRAIL_AHEAD 8",1))
        with self.assertRaises(ValueError):
            compare_feel(*logs[:3],logs[3].replace("CONTROL 2 -6","CONTROL 2 -5"),*logs[4:])

    def test_inspection(self):
        lines=generate("full").splitlines()
        landing=lines[481].split()
        landing[9]="-8.0"
        lines[481]=" ".join(landing)
        full="\n".join(lines)
        for i in range(420,485):
            values=list(map(float,lines[i+2].split()[2:]))
            values[10]=45.
            values[7]=-6.+(values[7]+6.)*.25
            lines[i+2]=f"GAZE_STEP {i} "+" ".join(map(str,values))
        held="\n".join(lines)
        self.assertEqual(check_inspection(full,held)["landing_pitch"],-.5)
        for wrong in (full,held.replace("STEP 490 0.0 ","STEP 490 1.0 "),held.replace("-6.5 ","-7.0 ")):
            with self.assertRaises(ValueError):
                check_inspection(full,wrong)

    def test_failures(self):
        text=generate("full")
        for wrong in (text.replace("CONTROL 11 ","CONTROL 22 "),text.replace("CONTROL 1 -6.0","CONTROL 1 nan"),
                      text.replace("CONTROL 2 -6","CONTROL 2 -30"),text.replace("full PASS","full FAIL"),
                      text.replace("CONTROL 1 -6.0 0.0","CONTROL 1 -6.0 7.0")):
            with self.assertRaises(ValueError):
                observed(wrong,"full")

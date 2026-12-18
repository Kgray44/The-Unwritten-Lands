"""Synthetic validation of the offline motion report, not Unreal evidence."""
import math
import unittest
from StepReport import compare
from LandingReport import analyze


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
        if airborne:
            row[2]=(460-t)*6.
            row[5]=-360.
        lines.append(f"GAZE_STEP {t} "+" ".join(map(str,row)))
    lines += [f"GAZE_STEPS PASS mode={mode} frames=720 shots=0","Log file closed,"]
    return "\n".join(lines)


class Steps(unittest.TestCase):
    def test_controls(self):
        self.assertEqual(compare(example("steady"),example("natural"))["landing_frame"],460)

    def test_descent(self):
        # Synthetic sloped touchdown derived from the three-frame replay.
        def arm(mode):
            template=example("steady" if mode=="steady" else "natural")
            lines=template.splitlines()
            for i in range(720):
                vals=list(map(float,lines[i+2].split()[2:]))
                age=(i-459)/60.
                vals[2]=.68+(459-i)*10.59 if i<460 else -1.3*(i-460)
                if 454<=i<=459:
                    vals[5]=-643.33
                if 454<=i<510:
                    lag=5.*math.exp(-max(0.,age-1./60.)*6.)
                    vals[13]=64.+lag
                    if age>0. and mode!="steady":
                        strength=.75*(643.33-200.)/480.
                        if mode=="revised":
                            age-=.68/643.33
                            c=min(1.,age*60.)
                            fade=min(1.,max(0.,(.8-age)/.3))
                            vals[13]-=(lag*strength*.5*(c+c*c)*(1.-math.exp(-age/.012))*
                                       math.exp(-age/.18)*fade**2*(3.-2.*fade))
                        if age<.8:
                            vals[13]-=strength*1.6*(age/.065)*math.exp(1.-age/.065)
                lines[i+2]=f"GAZE_STEP {i} "+" ".join(map(str,vals))
            return "\n".join(lines)
        a,b,c=map(arm,("steady","former","revised"))
        self.assertLess(analyze(a,b,c)["max_model_error_cm"],.001)
        current=compare(a,c,touchdown=True)
        self.assertGreater(current["peak_vertical_shift"],2.35)
        self.assertLess(current["peak_motion_excluding_relief"],2.35)
        with self.assertRaises(ValueError):
            compare(a,c)
        with self.assertRaises(ValueError):
            compare(a,b,touchdown=True)
        with self.assertRaisesRegex(ValueError,"Unbounded vertical"):
            compare(a.replace(" 69.0 "," 72.0 "),c,touchdown=True)
        for index,reason in ((280,"Excess motion"),(469,"Downhill eye"),(475,"Excess motion")):
            lines=c.splitlines()
            fields=lines[index+2].split()
            fields[15]=str(float(fields[15])-3.)
            lines[index+2]=" ".join(fields)
            with self.assertRaisesRegex(ValueError,reason):
                compare(a,"\n".join(lines),touchdown=True)
        with self.assertRaises(ValueError):
            analyze(a,b,b)
        with self.assertRaises(ValueError):
            analyze(a,b,c.replace("STEP 10 ","STEP 13 "))
        with self.assertRaises(ValueError):
            compare(a,b.replace("-643.33","0."))

    def test_reject_false_pass(self):
        a,b=example("steady"),example("natural")
        for broken in (a.replace("steady","natural"),b.replace("natural PASS","natural FAIL"),
                       b.replace("STEP 58 ","STEP 59 "),b.replace("84a44bd3","84a44bd4"),
                       b.replace("STEP 21 0 ","STEP 21 10 "),b.replace(" 90 "," 65 "),
                       b.replace("STEP 51 0 ","STEP 51 nan ")):
            with self.assertRaises(ValueError):
                compare(a,broken)

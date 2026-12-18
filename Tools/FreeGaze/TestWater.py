"""Synthetic water-route rejection cases, independent of any Unreal run."""
import unittest
from WaterReport import compare, read, LENS


def sample(mode):
    lens = mode=="lens"
    body=["GENESIS_ISLAND digest=84a44bd3 vertices=66049", "GENESIS_WADE entered", "GAZE_FORD third",
          "GENESIS_WADE deep", "GAZE_FORD eye"]
    def probes(parts):
        if lens:
            body.extend(f"GAZE_PROBE {p} PASS" for p in parts)
    probes(LENS[:3])
    previous=70
    for i in range(120):
        stage = 2 if i<10 else 3 if i<50 else 4
        if i==50:
            body.extend(["GENESIS_RETURN nearby=1", "GENESIS_WADE boots restored"])
            probes(LENS[3:])
        angle = 36 if lens and (35<=i<50 or 80<=i<90) else 90
        first = int(i<15 or 42<=i<50)
        radius = 70 if first else 320
        if mode=="gaze":
            radius = 70+50*min(5,max(0,min(i-14,46-i))) if i<50 else 320
        if lens and 10<=i<50:
            radius = 70
        near=int(radius<100)
        x,z = (6000+i,35-3.6*i) if i<50 else (5500,38)
        body.append(f"GAZE_WATER {mode} {stage} {i/60:.4f} {x} 0 {z} {radius} {abs(radius-previous)} {angle} {first} {near}")
        previous=radius
    return "\n".join(body+[f"GAZE_FORD PASS dry=320 mode={mode}", "GENESIS_WADE PASS", "Log file closed,"])


class Water(unittest.TestCase):
    def test_path(self):
        runs={k:read(sample(k),k) for k in ("stock","gaze","lens")}
        self.assertEqual(compare(runs)["views"]["gaze"]["wet_samples"],40)
        for before,after in (("84a44bd3","aaaaaaa4"),(" 5500 0 "," 5520 0 ")):
            runs["gaze"]=read(sample("gaze").replace(before,after),"gaze")
            with self.assertRaises(ValueError):
                compare(runs)

    def test_wade_stage_changes_on_next_tick(self):
        text=sample("gaze")
        late=text.replace("gaze 4 0.8333 5500 0 38 320 250 90 0 0",
                          "gaze 3 0.8333 5500 0 38 70 0 90 1 1")
        # Keep the first dry body view for the rest of this same frame.
        self.assertNotEqual(text,late)
        result=read(late,"gaze")
        self.assertEqual(result[2]["shore_cut_cm"],0.)
        self.assertEqual(result[2]["wet_samples"],40)
        shifted=late.replace("GENESIS_RETURN nearby=1\n","")
        with self.assertRaises(ValueError):
            read("GENESIS_RETURN nearby=1\n"+shifted,"gaze")

    def test_reject_snap_and_lost_eye(self):
        snap=sample("stock").replace("stock","gaze")
        with self.assertRaisesRegex(ValueError,"blend"):
            read(snap,"gaze")
        missing=sample("gaze").replace(" 90 1 1"," 90 1 0")
        with self.assertRaisesRegex(ValueError,"endpoint"):
            read(missing,"gaze")
        large=sample("gaze").replace(" 50 90 0 0"," 250 90 0 0",1)
        with self.assertRaisesRegex(ValueError,"snap"):
            compare({"stock":read(sample("stock"),"stock"),"gaze":read(large,"gaze")})

    def test_wrong_session(self):
        for before,after in (("release PASS","release FAIL"),("0.0167","0.0267"),
                             ("36 1 1","90 1 1"),("boots restored","no return"),
                             ("mode=lens","mode=gaze"),("Log file closed,","")):
            with self.subTest(before=before):
                self.assertIn(before,sample("lens"))
                with self.assertRaises(ValueError):
                    read(sample("lens").replace(before,after),"lens")

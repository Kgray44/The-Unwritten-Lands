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
    for i in range(120):
        stage = 2 if i<10 else 3 if i<50 else 4
        if i==50:
            body.extend(["GENESIS_RETURN nearby=1", "GENESIS_WADE boots restored"])
            probes(LENS[3:])
        angle = 36 if lens and (35<=i<50 or 80<=i<90) else 90
        near = int(i<15 or 42<=i<50)
        x,z = (6000+i,35-3.6*i) if i<50 else (5500,38)
        body.append(f"GAZE_WATER {mode} {stage} {i/60:.4f} {x} 0 {z} {70 if near else 320} 2 {angle} {near} {near}")
    return "\n".join(body+[f"GAZE_FORD PASS dry=320 mode={mode}", "GENESIS_WADE PASS", "Log file closed,"])


class Water(unittest.TestCase):
    def test_path(self):
        runs={k:read(sample(k),k) for k in ("stock","gaze","lens")}
        self.assertEqual(compare(runs)["views"]["gaze"]["wet_samples"],40)
        for before,after in (("84a44bd3","aaaaaaa4"),(" 5500 0 "," 5520 0 ")):
            runs["gaze"]=read(sample("gaze").replace(before,after),"gaze")
            with self.assertRaises(ValueError):
                compare(runs)

    def test_wrong_session(self):
        for before,after in (("release PASS","release FAIL"),("0.0167","0.0267"),
                             ("36 1 1","90 1 1"),("boots restored","no return"),
                             ("mode=lens","mode=gaze"),("Log file closed,","")):
            with self.subTest(before=before):
                self.assertIn(before,sample("lens"))
                with self.assertRaises(ValueError):
                    read(sample("lens").replace(before,after),"lens")

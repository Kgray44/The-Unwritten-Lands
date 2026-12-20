"""Portable math and parsing controls only. Fixtures do not represent gameplay."""
import unittest
import math
from GazePier import verify, FRAMES, BOXES, distance, sample


def row(frame,first=False,x=-63,y=22,z=380,near=4,dx=0.,dy=0.):
    eye=(x,y,z)
    pts=[eye]+[(x+near,y+dx+a,z+dy+b) for a,b in [(-4,2.25),(4,2.25),(-4,-2.25),(4,-2.25)]]
    direction=(near,dx,dy)
    ray=tuple(n/math.hypot(*direction) for n in direction)
    gaps=[min(distance(p,c,h) for _,c,h in BOXES) for p in pts]
    def xyz(v):
        return ",".join(f"{n:.6f}" for n in v)
    return (f"GAZE_PIER frame={frame} ok=1 first={int(first)} rect=1280x720 cut=0 blocked=0 probe=12.000 "
            f"home=22.000 pawn=111,0,277 start=111,0,285 eye={xyz(eye)} ray={xyz(ray)} "
            f"tl={xyz(pts[1])} tr={xyz(pts[2])} bl={xyz(pts[3])} br={xyz(pts[4])} gap={xyz(gaps)}")


def session(first=False,finish=1412):
    lines=['REEL_SITE base=X=0 Y=0 Z=100 low=0']
    for f in FRAMES:
        k=(f+1)%1000
        prefix=f"[2026.12.20-00.41.22:961][{k:3d}]"
        lines.append(prefix+f'LogCsvProfiler: Display: CSVEvent "CsvExecCommand : Shot ShowUI" [Frame {f}]')
        if f==finish:
            lines.append(prefix+"LogTemp: Display: REEL_STEP finished=1")
        if f==1426:
            lines.append(prefix+"LogTemp: Display: REEL_READ grounded=1 deck=1 claimed=0 relative=X=111")
        if f in FRAMES:
            lines.append(prefix+"LogTemp: Display: "+row(f+3001,first,dx=.4,dy=.12))
        lines.append(prefix+f'LogCore: Display: Tracing Screenshot "Shot{f}" taken with size: 1280 x 720')
    return "\n".join(lines+["LogExit: Exiting."])


class Pier(unittest.TestCase):
    def test_matrix(self):
        for first in (True,False):
            for finish in (1409,1411,1412,1413,1414):
                readings=verify(session(first,finish),not first)
                self.assertEqual([r["csv"] for r in readings if r["finished"]],[finish])
                self.assertEqual(len(readings),22)

    def test_incomplete(self):
        for finish in (1394,1405,1426):
            with self.assertRaises(ValueError):
                verify(session(finish=finish))
        s=session()
        for a,b in [
            ("REEL_SITE base=",""),
            ('[Frame 1412]','[Frame 1411]'),
            ("frame=4413","frame=4412"),
            ("frame=4404 ok=1","frame=4404 ok=0"),
            ("[413]LogTemp: Display: GAZE_PIER","[414]LogTemp: Display: GAZE_PIER"),
            ("first=0","first=1"),
            ('Shot1411" taken with size: 1280 x 720','Shot1411" taken with size: 1281 x 720'),
            ("Shot1414","Shot1413"),
            ("home=22.000","home=21.000"),
            ("frame=4412 ok=1","frame=4412 ok=0"),
            ("GAZE_PIER frame=","GAZE_PIER probe=12 frame="),
            ("gap=","gap=nan,"),
            ("ray=","ray=0,"),
            ("REEL_STEP finished=1","REEL_STEP unfinished"),
            ("grounded=1 deck=1","grounded=1 deck=0"),
            ("LogExit: Exiting.",""),
        ]:
            with self.subTest(a=a):
                self.assertIn(a,s)
                with self.assertRaises(ValueError):
                    verify(s.replace(a,b,1),True)

    def test_geometry(self):
        def check(s):
            return sample(s,True,"1280x720")
        self.assertEqual(len(BOXES),18)
        self.assertGreater(min(check(row(1))["gap"]),24.)
        with self.assertRaisesRegex(ValueError,"near volume crosses beam"):
            check(row(2,x=-36,y=0,z=450,near=91))
        with self.assertRaisesRegex(ValueError,"inside pier"):
            check(row(3,x=-26,y=0,z=450,near=34))
        with self.assertRaisesRegex(ValueError,"lacks sphere"):
            check(row(4,x=-15,y=0,z=450,near=4))
        with self.assertRaisesRegex(ValueError,"off-centre"):
            check(row(5).replace("ray=1.000000,0.000000,0.000000","ray=0.995037,0.099504,0.000000"))
        with self.assertRaisesRegex(ValueError,"disagree"):
            check(row(6).split("gap=")[0]+"gap=12,12,12,12,12")
        with self.assertRaisesRegex(ValueError,"invalid near winding"):
            check(row(7).replace("tl=","old=").replace("tr=","tl=").replace("old=","tr="))


if __name__=="__main__":
    unittest.main()

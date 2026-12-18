"""Synthetic log parsing only. These fixtures do not stand for a game run."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"/"Landscape"))
import Compare
import Gallery


def fixture(active,valley=False):
    result = []
    times=Compare.STILLS if not valley else (*Compare.STILLS[:6],*Compare.FORD)
    for k in (*times,*range(189,197)):
        face = max(0,(k-Compare.WARMUP-850)//288)
        if k in Compare.FORD and valley:
            face=(0,1,2,3,4,1)[Compare.FORD.index(k)]
        x = max(0,min(1700 if valley else 7900,(k-Compare.WARMUP)*15))
        result.append(f"LANDSCAPE shot={k:04d} ready={active} digest=1234abcd "
                      f"pawn=X={x} Y=0 Z=1 eye=X=1 Y=2 Z=3 angle=P=0 Y=0 R=0 fov=90.000 "
                      f"first={int(Compare.WARMUP+133<=k<=Compare.WARMUP+397)} floor=1.000 face={Compare.FACES[face]} rain=0.00 wind=1.00 "
                      f"valid=1 dt=0.041666667 seconds={k/24:.6f} wx=1 wy=0 wet=0 elevation=3 yaw=0 light=5")
    if active:
        result += ["LANDSCAPE trunk_hits=16/16 visual_bodies=0 stock_visible=0","LANDSCAPE swap frame=193","LENS_END_V1 epoch=1 groups=3 instances=10","LANDSCAPE reef=Arch",
                   "LANDSCAPE reach drop_m=0.3"]
    route="valley" if valley else "walk"
    if valley:
        result.append("LANDSCAPE valley hold=1728 distance_cm=78.0 upstream=130.0")
    result.append(f"LANDSCAPE {route} END active={active} ready={active}")
    return result


class TestPair(unittest.TestCase):
    def test_positive_and_drift(self):
        with TemporaryDirectory() as d:
            log = Path(d)/"fixture.log"
            log.write_text("\n".join(fixture(0)))
            a = Compare.read(log,0,False)
            lines = fixture(1)
            log.write_text("\n".join(lines))
            self.assertFalse(Compare.pairs(a,Compare.read(log,1,False)))
            lines[2]=lines[2].replace("P=0","P=1")
            log.write_text("\n".join(lines))
            self.assertEqual(Compare.pairs(a,Compare.read(log,1,False)),[Compare.WARMUP])

    def test_viewer_pairs_only(self):
        with TemporaryDirectory() as d:
            data=[]
            for active in (0,1):
                log=Path(d)/"synthetic.log"
                log.write_text("\n".join(fixture(active)))
                data.append(Compare.read(log,active,False))
            shots=Gallery.frames(*data,193)
            self.assertEqual({k for _,k in shots},data[0].keys())
            self.assertEqual(len(shots),len(data[0]))
            # The last moving ford frame belongs only to film runs.
            for side in data:
                side[551]=side[539]
            self.assertIn(("The ford",551),Gallery.frames(*data,193))
            with self.assertRaises(ValueError):
                Gallery.frames(*data,194)
            del data[1][193]
            with self.assertRaises(ValueError):
                Gallery.frames(*data,193)

    def test_world_clock_and_face(self):
        with TemporaryDirectory() as d:
            log=Path(d)/"fixture.log"
            body="\n".join(fixture(1))
            for token,bad in (("valid=1","valid=0"),("0.041666667","0.03333333"),
                              ("Ocean Tempest","Morning Stillness"),("seconds=1.083333","seconds=1.0")):
                log.write_text(body.replace(token,bad))
                with self.assertRaises(ValueError):
                    Compare.read(log,1,False)

    def test_restore_after_ford(self):
        with TemporaryDirectory() as d:
            log=Path(d)/"fixture.log"
            body="\n".join(fixture(1,True))
            log.write_text(body)
            frames=Compare.read(log,1,False,True)
            self.assertEqual(frames[Compare.FORD[-1]][8],"Golden Coast")
            log.write_text(body.replace("X=1700","X=0"))
            with self.assertRaises(ValueError):
                Compare.read(log,1,False,True)
            log.write_text("Moonlit Waters".join(body.rsplit("Golden Coast",1)))
            with self.assertRaises(ValueError):
                Compare.read(log,1,False,True)

    def test_render_controls(self):
        with TemporaryDirectory() as d:
            a,b=Path(d)/"a",Path(d)/"b"
            log=("LogInit: Command Line: -game -Deterministic -Benchmark -fps=24 -LandscapeWalk "
                 "-WaymarkTest -FaceControls -GroveTest -RenderOffscreen -unattended -UserDir=stock\n"
                 "LogRHI: Name: Test adapter\nCreating D3D12 RHI with Max Feature Level SM6\n"
                 +"\n".join(f']{name} = "0"' for name in Compare.CVARS))
            a.write_text(log)
            trial=log.replace("=stock","=stand -LivingLandscape")
            b.write_text(trial)
            Compare.matching_run(a,b)
            for key,bad in (("=stand","=stock"),("Test adapter","Other"),("r.VSync","missing"),
                            ("-fps=24","-fps=25"),("-GroveTest","-GroveTest -LandscapeValley"),
                            ('ScreenPercentage = "0"','ScreenPercentage = "50"')):
                b.write_text(trial.replace(key,bad))
                with self.assertRaises(ValueError):
                    Compare.matching_run(a,b)

    def test_failed_contact_is_separate_from_visual_matching(self):
        with TemporaryDirectory() as d:
            log=Path(d)/"synthetic.log"
            issue="LANDSCAPE trunk_hits=7/16 visual_bodies=0 stock_visible=0"
            body="\n".join(fixture(1)).replace("16/16","7/16")
            log.write_text(body)
            with self.assertRaisesRegex(ValueError,"FAIL  7/16"):
                Compare.read(log,1,False)
            self.assertIn(432,Compare.read(log,1,False,visual_only=True))
            self.assertIn("7/16",Compare.notice(body))
            for bad in ("",issue+"\n"+issue,issue.replace("7/16","17/16"),
                        issue.replace("bodies=0","bodies=1"),issue.replace("visible=0","visible=1")):
                log.write_text(body.replace(issue,bad))
                with self.assertRaises(ValueError):
                    Compare.read(log,1,False,visual_only=True)

    def test_corrupt_and_incomplete(self):
        items = fixture(1)
        for lines in (items[1:],items+[items[2]],items[:-1],items[:25]+items[26:],
                      items+["GENESIS_REVIEW YIELD"],items+["LANDSCAPE stock fallback"]):
            with TemporaryDirectory() as d:
                log=Path(d)/"fixture.log"
                log.write_text("\n".join(lines))
                with self.assertRaises(ValueError):
                    Compare.read(log,1,False)


if __name__=="__main__":
    unittest.main()

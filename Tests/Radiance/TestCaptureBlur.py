import sys
import unittest
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CaptureBlur as cb


def example(fault=False):
    lines=[]
    for f in (999,1000,1001,1002):
        capture=f in (1000,1001)
        if capture:
            lines.append(f'CsvExecCommand : Shot" [Frame {f-1}]')
        bad=fault and capture
        lines.extend((f"MOTION_HOST f={f} view={2 if bad else 0} first=1 saved=-1 reduced=0 trial=1 weight=1 requested={-1 if bad else 0}",
                      f"RAD_VIEW f={f} key=1 blur={.12 if bad else 0} blurShow=1 blurQuality=4 blurMax=2 output=0,0,1600,900",
                      f"RAD_BUFFER f={f} size=1600,900"))
        if capture:
            lines.append(f'[{f%1000:3d}]LogCore: Display: Tracing Screenshot "ScreenShot{f-1000:05d}" taken with size: 1600 x 900')
    return "\n".join(lines+["RAD_STOP pending=0","LogExit: Exiting."])


class Capture(unittest.TestCase):
    def test_reject_regression(self):
        self.assertEqual(len(cb.audit(example(),mode="first")[0]),2)
        with self.assertRaises(ValueError):
            cb.audit(example(True))
        for key,other in (("blur=0","blur=0.12"),("requested=0","requested=-1"),
                          ("view=0","view=2"),("1600 x","1280 x"),("ScreenShot00001","ScreenShot00000"),
                          ("[  0]","[  2]"),("RAD_VIEW f=1000","missing"),("RAD_BUFFER f=999","missing"),
                          ("f=1001","f=1002"),("trial=1","trial=0"),("pending=0","pending=1")):
            with self.subTest(key=key), self.assertRaises(ValueError):
                cb.audit(example().replace(key,other,1))

    def test_saved_reduced_and_optics(self):
        for mode,target in (("third",0),("first",0),("workshop",1),("optics",2)):
            for saved in range(-1,101):
                for reduced in (0,1):
                    value=saved if target==2 else (0 if reduced else max(saved,0))
                    h=dict(view=target,trial="1",saved=saved,reduced=str(reduced),weight=1,
                           requested=value,first=str(int(mode=="first")))
                    self.assertEqual(cb.policy(h,dict(blur=.12 if value<0 else value/100),mode),value)

    def test_source(self):
        if not source:
            self.skipTest("pass the integrated WayfinderLens.cpp")
        body=source.read_text(encoding="utf-8-sig").split("if (Eligible && OnPawn)",1)[1].split("const int Blur =",1)[0]
        for name in ("OwnsOptics()","HasOpticalBlend()","!WalkingLens","EBlurView::OpticalPawn",
                     "Bench->OwnsView","EBlurView::Workshop"):
            self.assertIn(name,body)
        for name in ("CaptureFrame","FScreenshotRequest","GIsHighResScreenshot","GIsDumpingMovie"):
            self.assertNotIn(name,body)


source=None
if __name__=="__main__":
    if len(sys.argv)>1:
        source=Path(sys.argv.pop(1))
    unittest.main()

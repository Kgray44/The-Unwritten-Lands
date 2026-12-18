"""Unapplied source checks and synthetic B14/P16 separation."""
from hashlib import sha256
import subprocess
import unittest

from ..Experience import TestExperience as B14
from . import GameReadoutPatch as G, ReadoutTrial as T, ReadoutProfile as P


def fixture():
    log = B14.meter().replace("-WayfinderMeterCost", "-WayfinderMeterCost -WorldPerceptionCost")
    for i, c in enumerate(P.B14.CONDITIONS):
        marker = f"WAYFINDER profile={i}"
        line = (f"WAYFINDER perception={i} arm={c} first={100+225*i} last={280+225*i} checked=181 graph=181 "
                f"scans={181 if c else 0} labels={181 if c == 2 else 0} faults=0 wall_us=3000000")
        log = log.replace(marker, line+"\n"+marker)
    return log


class GameReadout(unittest.TestCase):
    def test_patches_reviewed_separately(self):
        profile, _ = G.verified()
        expected = ("e803922d50a123c9d807b972c8f08b466930ef1fb6680183cc7bb3cd2d12d804"
                    if G.SRC+"DiscoveryMode.h" in profile else
                    "b5f392fc7405984782e9ef8a117e0b3dd1501c3ccc81d4733fce0eb491cf615d")
        for patch, n, digest in (
            (G.patch(), 1, "7b9a64d8d6cae5c765e6b5d43a7d9979d49c52056763dab6de0d271fb2cad7a8"),
            (T.patch(), 3, expected)):
            self.assertEqual(patch.count("+++ b/"), n)
            self.assertEqual(sha256(patch.encode()).hexdigest(), digest)
            subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                           cwd=G.ROOT, check=True, input=patch.encode(), timeout=10)

    def test_mixed_solo_trial_rejected(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from .MeadowReplay import WATER_INPUTS

        profile, _ = G.verified()
        self.assertIn(profile,(G.SOLO,G.TRACKING,G.SPRINT,G.COLD,G.BED))
        with TemporaryDirectory() as folder:
            root = Path(folder)
            for name in list(profile)+[G.SRC+item for item in WATER_INPUTS]:
                target = root/name
                target.parent.mkdir(parents=True,exist_ok=True)
                with (G.ROOT/name).open("rb") as source:
                    data = source.read(131073)
                self.assertLessEqual(len(data),131072)
                target.write_bytes(data)
            self.assertEqual(G.patch(root),G.patch())
            extra = tuple(k for k in ("Performance/Perception/TurnWork.h","CoastRill.h")
                          if G.SRC+k in profile)
            for name in ("Island.cpp","Meadow.cpp","Performance/Perception/MeadowResidency.h",
                         "Performance/Perception/TurnWorkUE.h","Camera/FreeGazeCamera.cpp",
                         "Camera/FreeGazeCamera.h","Camera/GazeMotion.h",*extra,*WATER_INPUTS):
                target = root/G.SRC/name
                data = target.read_bytes()
                target.write_bytes(data+b" ")
                with self.subTest(name=name), self.assertRaises(ValueError):
                    G.verified(root)
                target.write_bytes(data)

    def test_review_complete_proof_update(self):
        self.assertEqual({k for k in G.COLD if G.COLD[k]!=G.SPRINT.get(k)}, {
            G.SRC+"Meadow.cpp",G.SRC+"Performance/Perception/TurnWork.h",
            G.SRC+"Performance/Perception/TurnWorkUE.h"})

    def test_bed_inputs_require_sampler_triangle_and_matching_counters(self):
        self.assertEqual({k for k in G.BED if G.BED[k]!=G.COLD.get(k)}, {
            G.SRC+"Meadow.cpp",G.SRC+"CoastRill.h",G.SRC+"Performance/Perception/TurnWork.h",
            G.SRC+"Performance/Perception/TurnWorkUE.h"})

    def test_sprint_uses_tracking_set_only(self):
        self.assertEqual({k for k in G.SPRINT if G.SPRINT[k]!=G.TRACKING[k]}, {G.CACHE})
        self.assertEqual({k for k in G.SPRINT if G.SPRINT[k]!=G.SOLO[k]}, {
            G.CACHE,G.SRC+"Camera/FreeGazeCamera.cpp",G.SRC+"Camera/FreeGazeCamera.h",
            G.SRC+"Camera/GazeMotion.h"})

    def test_camera_controls_are_separate_from_meter_cost(self):
        for arm in ("-FreeGaze", "-GazePreferences", "-GazeRestart", "-FieldCamera", "-FieldEvidence",
                    "-TurnSurvey"):
            with self.subTest(arm=arm), self.assertRaises(ValueError):
                P.report(fixture().replace("-game", "-game "+arm))
        view = (G.ROOT/(G.SRC+"Equipment/FieldView.cpp")).read_text(encoding="utf8")
        shutter = (G.ROOT/(G.SRC+"Equipment/FieldPrint.cpp")).read_text(encoding="utf8")
        self.assertIn("HUD->CleanView=true", view)
        self.assertIn("Suppressed->CleanView=false", view)
        self.assertIn("HUD->CaptureFrame=ShutterFrame", shutter)
        self.assertIn("FScreenshotRequest::IsScreenshotRequested()", shutter)

    def test_report_focus_and_capture_order(self):
        source = (G.ROOT/G.PAGE).read_text(encoding="utf8")
        target = G.generate(source)
        for name in ("Frame report", "Show FPS"):
            self.assertLess(target.index('Add(TEXT("'+name+'")'), target.index('Add(TEXT("World perception")'))
        self.assertLess(target.index("Capture.Meter.Start"), target.index("Capture.BeforeMenu.Count=0"))
        self.assertLess(target.index("Source->Stop();"), target.index("Meter.Stop()"))
        self.assertLess(target.index("ReadCanvas("), target.index("!Session->Performance->Chart"))
        self.assertIn("CleanView || CaptureFrame==GFrameCounter", target)
        self.assertNotIn("WorldPerceptionCost", target)
        with self.assertRaises(ValueError):
            G.generate(target)

    def test_ordinary_and_perception_are_distinct(self):
        r = P.report(fixture())
        self.assertEqual(r["presentation"], "NOT RUN")
        self.assertEqual([sum(w["audit"][key] for w in r["windows"])
                          for key in ("graph", "scans", "text_submissions")], [1629, 1086, 543])
        self.assertEqual(r["paired_differences"]["chart_minus_hidden"]["p50_ms"]["median"], 1.)
        with self.assertRaises(ValueError):
            P.B14.profile(fixture().splitlines())
        for ordinary in (B14.meter(), B14.submitted()):
            with self.assertRaises(ValueError):
                P.report(ordinary)

    def test_receipt_damage(self):
        for old, new in (("-WorldPerceptionCost", ""), ("-game", "-game -WorldPerceptionCost"),
                         ("-game", "-game -fps=60"), ("-game", "-game -WayfinderMeterAudit"),
                         ("first=100", "first=99"), ("graph=181", "graph=0"),
                         ("scans=181", "scans=0"), ("labels=181", "labels=0"),
                         ("labels=0", "labels=181"), ("checked=181", "checked=180"),
                         ("faults=0", "faults=1"), ("arm=0", "arm=1"),
                         ("wall_us=3000000", "wall_us=2999000"), ("perception=3", "perception=4"),
                         ("LogExit: Exiting.", "GENESIS_REVIEW YIELD player\nLogExit: Exiting.")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                P.report(fixture().replace(old, new, 1))

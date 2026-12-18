"""Independent corner oracle, cut continuity and end-to-end optional PIE receipt."""
import itertools
import json
import math
import random
import unittest
from types import SimpleNamespace as Obj

from . import ColumnReplay, TurnReceipt as R, TurnSurvey as T
from .TestTurnSurvey import CMD, point
from .TestTurnReceipt import DONE, REV, log, run_mock


def camera(pitch=0., yaw=0., orthographic=False):
    # Synthetic rolled perspective with a shifted principal point. The oracle
    # uses the existing independent metre-space, homogeneous replay matrix.
    v = dict(width=1260, height=782, cx=620., cy=408., rx=750., ry=200., ux=200., uy=-750.,
             x=101010.1, y=-335.4, z=281.91, pitch=pitch, yaw=yaw)
    lens = Obj(get_camera_location=lambda: point(v["x"], v["y"], v["z"]),
               get_camera_rotation=lambda: Obj(pitch=pitch, yaw=yaw))
    pc = Obj(get_viewport_size=lambda: (v["width"], v["height"]))
    m = ColumnReplay.matrix(v)

    def clip(p):
        return [sum(a*b for a, b in zip((*[c*.01 for c in p], 1.), col)) for col in zip(*m)]

    def screen(controller, p, relative):
        if controller != pc or relative:
            raise AssertionError("expected the absolute player viewport")
        x, y, _, w = clip(T.xyz(p))
        if orthographic:
            w = 2.
        return point(630+631*x/w, 391-392*y/w)

    api = Obj(Vector=point, GameplayStatics=Obj(project_world_to_screen=screen))
    return (api, pc, lens), clip


class TestTurnLens(unittest.TestCase):
    def test_against_eight_corners_in_homogeneous_space(self):
        rng = random.Random(1166)
        for angles in ((0., 0.), (-67., -179.9), (89., 120.), (17., 85.)):
            args, clip = camera(*angles)
            eye = T.xyz(args[2].get_camera_location())
            view = T.calibrate(*args)
            for _ in range(600):
                xyz = [c+rng.uniform(-4400, 4400) for c in eye]
                half = [rng.uniform(1, 1300) for _ in xyz]
                corners = [clip([x+s*(h+43) for x,h,s in zip(xyz,half,sign)])
                           for sign in itertools.product((-1,1), repeat=3)]
                distances = [(w, w+x, w-x, w+y, w-y) for x,y,_,w in corners]
                expected = "outside" if any(max(c)<0 for c in zip(*distances)) else "potential"
                self.assertEqual(view.classify(xyz, half, 43), expected)
            self.assertEqual(view.classify(eye, (1,1,1), 43), "potential")

    def test_no_invented_camera(self):
        for mode in ("orthographic", "missing", "singular", "nonfinite", "height"):
            args, _ = camera(orthographic=mode == "orthographic")
            if mode == "height":
                args[1].get_viewport_size = lambda: (1920, 0)
            elif mode != "orthographic":
                p = {"missing": None, "singular": point(), "nonfinite": point(float("nan"))}[mode]
                args[0].GameplayStatics.project_world_to_screen = lambda *a: p
            with self.subTest(mode=mode), self.assertRaises(T.SurveyError):
                T.calibrate(*args)

    def test_cut_requires_uninterrupted_residency(self):
        survey = T.LensSurvey()
        behind, front = (99810.,-335.,282.), (102210.,-335.,282.)
        args, _ = camera()
        def row(i, p):
            return ((i, "id"+str(i)), i, p, (1,1,1))
        survey.observe(*args, 43., T.LEG, [row(i, behind) for i in (1,2,3)])
        survey.observe(*args, 43., T.LEG+1, [row(1, front), row(3, behind)])
        args, _ = camera(yaw=180.)
        survey.observe(*args, 43., T.LEG+2, [row(1, front), row(2, behind), row(3, behind)])
        self.assertEqual(survey.cuts, [dict(tick=362, live=3, retained=2, potential=[2,5],
                                            revealed=[1,3], arrived=[1,2])])

    def test_opt_in_only(self):
        self.assertEqual(T.settings(CMD+" -TurnLens"), (7, True))
        self.assertEqual(T.settings(CMD.replace("TurnSurvey.py", " -TurnLens /TurnSurvey.py")), (7, False))
        with self.assertRaises(T.SurveyError):
            T.settings(CMD+" -TurnLegacy5 -TurnLens")
        with self.assertRaises(T.SurveyError):
            T.settings(CMD+" -TurnLens -turnlens")

    def test_live_callback_fixture_and_log_integrity(self):
        rows = run_mock(lens_mode=True)
        self.assertEqual(rows[-1], "GENESIS_TURN PASS")
        text = log(rows, lens_mode=True)
        report = R.parse(text, DONE, REV, lens=True)
        self.assertIsNone(report["visibility"])
        data = report["lens"]
        # A second tile is present for frames 0..179 and 540..719 every
        # 720 ticks. At the cut endpoint 720 the previous direction holds.
        self.assertEqual(data["potential"], [1080,1080])
        self.assertEqual(data["outside"], [1082,1082])
        self.assertEqual(data["unknown"], [0,0])
        self.assertEqual([c["revealed"] for c in data["cuts"]], [[0,0],[2,2],[0,0]])
        with self.assertRaises(ValueError):
            R.parse(text, DONE, REV)
        with self.assertRaises(ValueError):
            R.parse(text.replace(" -TurnLens",""), DONE, REV, lens=True)
        for field, wrong in (("unknown",[1,1]), ("potential",[30,30]), ("width",False),
                             ("pad_cm",float("nan")), ("max_ns",0), ("total_ns",1),
                             ("cuts",data["cuts"][1:]), ("visible",23)):
            new = json.dumps(data | {field: wrong}, sort_keys=True)
            with self.subTest(field=field), self.assertRaises(ValueError):
                R.parse(text.replace(json.dumps(data, sort_keys=True),new), DONE, REV, lens=True)
        cut = data["cuts"][1]
        for field, wrong in (("retained",0), ("arrived",[1,1]), ("revealed",[1,2]), ("tick",722)):
            with self.subTest(field=field), self.assertRaises(ValueError):
                R.parse(text.replace(json.dumps(cut, sort_keys=True),
                                     json.dumps(cut | {field: wrong}, sort_keys=True)), DONE, REV, lens=True)


if __name__ == "__main__":
    unittest.main()

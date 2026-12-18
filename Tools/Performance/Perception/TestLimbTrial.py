"""074 limb phase tests on reviewed source and synthetic material slots."""
from hashlib import sha256
import math
from struct import pack, unpack
import subprocess
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from . import LimbTrial as trial


def f32(x):
    return unpack("f", pack("f", x))[0]


def survey():
    source = (trial.ROOT/trial.TARGET).read_text(encoding="utf8")
    ns = {}
    with patch.dict("sys.modules", unreal=SimpleNamespace()):
        exec(compile(trial.instrument(source), "FootSurvey.py", "exec"), ns)
    cls = ns["ContactSurvey"]
    obj = cls.__new__(cls)
    obj.change = None
    obj.shower = False
    obj.audit = obj.advance = True
    obj.maximum = obj.error = obj.start = obj.phase_checks = 0
    obj.previous = obj.slips = None
    obj.event = (100., "dry")
    return obj


def tick(obj, time, angles, speeds, count=2):
    params = {name: SimpleNamespace(r=x, g=y) for name, (x, y) in zip(
        ("LegPhase0", "LegFlow0", "LegFlow1"), (angles, *speeds), strict=True)}
    obj.stream = SimpleNamespace(get_vector_parameter_value=params.__getitem__,
                                 get_scalar_parameter_value=lambda key: count)
    return obj.tick(time, None)


class TestLimbTrial(unittest.TestCase):
    def test_patch(self):
        delta = trial.patch()
        self.assertEqual(delta.count("--- a/"), 1)
        key = trial.digest((trial.ROOT/trial.TARGET).read_text(encoding="utf8").encode())
        expected = {trial.PINS[trial.TARGET]: "833a6a65d57bbd4a9f7d6bef87aacdbb35704ecceb26c1842bfcfbfeb9777c3e",
                    trial.FOAM[trial.TARGET]: "3caa5c33112c923ec5de653971fa1268897874a5ea1e37a52aec172291cbb4b2",
                    trial.TIDE[trial.TARGET]: "461810d67d58ed7941263f5d0b7d95e2d3dbb258e1842f7a119f0478ed933598",
                    trial.SHINS[trial.TARGET]: "f7711bb0f1a14f9f7f415f84d905b6c622e0cef47cb40b98d719bf23d59ffcfe",
                    trial.WINDWARD[trial.TARGET]: "1c1013bf1f61decc61d56aa3dbd70d2e24e7b20c8c23d7eb9a582d02c7470576"}[key]
        self.assertEqual(sha256(delta.encode()).hexdigest(), expected)
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"], input=delta.encode(),
                       cwd=trial.ROOT, timeout=10, check=True)
        for path in trial.PINS:
            with self.assertRaises(ValueError):
                trial.checked(path, (trial.ROOT/path).read_bytes()+b" ")

    def test_survey_uses_previous_slip_and_wrap(self):
        obj = survey()
        initial = (f32(200.*math.pi-.01), f32(2.))
        a, b = ((.3, -.4), (3., 4.)), ((0., 0.), (0., 0.))
        self.assertFalse(tick(obj, 0., initial, a))
        moved = (f32(-.01+2.75/60), f32(2.+10.1/60))
        self.assertFalse(tick(obj, 1/60, moved, b))
        self.assertLess(obj.error, .0001)
        self.assertEqual(obj.phase_checks, 1)
        tick(obj, 2/60, moved, a, 1)
        tick(obj, 3/60, (34., 36.), a)
        self.assertEqual(obj.phase_checks, 1)
        self.assertIsNotNone(obj.previous)

    def test_small_wrong_advances_evade_the_original_jump_bound(self):
        speed = ((0., 0.), (0., 0.))
        for delta in (0., -1.7/60, .03):
            obj = survey()
            tick(obj, 0., (2., 3.), speed)
            with self.assertRaises(ValueError):
                tick(obj, 1/60, (2.+delta, 3.+1.7/60), speed)
            obj.advance = False
            self.assertFalse(tick(obj, 1/60, (2.+delta, 3.+1.7/60), speed))
            self.assertEqual(obj.phase_checks, 1)

    def test_invalid_inputs(self):
        for args in ((0., 0., 0., 1.), (1., 2., 2/60, 0.), (0., math.nan, 1/60, 4.),
                     (0., 10.1/60, 1/60, math.inf), (700., 700.+1.7/60, 1/60, 0.)):
            with self.assertRaises(ValueError):
                trial.advance_error(*args)

    def test_receipt_needs_the_original_checker_and_both_lanes(self):
        text = ("LogInit: Command Line: -FootSurvey -LegAudit -StepReview -CheckLimbAdvance "
                "-Deterministic -fps=60 -SteeringAudit -CoastShots -OutletSaved\n"
                "GENESIS_FORD dry t=63.5\n"
                "GENESIS_LIMB_ADVANCE comparisons=7148 max_error_rad=0.000010000\n"
                "GENESIS_FORD continuous=3574 peak_rad=0.168335\n"
                "GENESIS_CONTACT_SURVEY PASS\nLog file closed,")
        with self.assertRaises(ValueError):
            trial.receipt(text)
        with patch.object(trial.Sleeve, "check", return_value="synthetic") as original:
            self.assertIn("comparisons=7148", trial.receipt(text))
            original.assert_called_once_with(text)
            for old, new in (("7148", "3574"), ("0.000010000", "0.000500001"), ("-FootSurvey", ""),
                             ("-FootSurvey", "-FootSurvey -StreamFoamControl"),
                             ("-fps=60", "-fps=60 -fps=30"), ("-LegAudit", "-LegAudit -SurveyBaseline"),
                             ("Log file closed,", ""), ("-CheckLimbAdvance", "-CheckLimbAdvance -CheckLimbAdvance")):
                with self.assertRaises(ValueError):
                    trial.receipt(text.replace(old, new))

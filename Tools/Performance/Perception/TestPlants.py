"""Integrity of the optional plant diagnostic only. No Unreal runtime."""
from hashlib import sha256
import io
import subprocess
import unittest
from unittest.mock import patch as mock_patch

from . import LimbTrial, PlantPatch as patch, Receipt
from .TestStages import STAGE, fixture, COMMAND
from .TestPairRoute import original_observer

FLAGS = COMMAND+" -PerceptionKeys -PerceptionStages -PerceptionPlants"
PLANT = "GENESIS_TILE_PLANTS role=host n=4 exact=1 changed=0 missing=0 oversize=0"


def sample():
    log, header, rows = fixture()
    for role in ("host", "peer"):
        stage = STAGE.replace("host", role)
        log = log.replace(stage, PLANT.replace("host", role)+"\n"+stage)
    return log, header, rows


def result(text, header, rows):
    return Receipt.verify(text, header, rows, True, True, True, True)


class Plants(unittest.TestCase):
    def test_current_survey_and_stage_controls(self):
        # Core retains the preceding four suites in the 075 historical group.
        # A valid old replay cannot establish that either new diff still fits.
        root = patch.stage.ObserverPatch.ViewTrial.ROOT
        expected = {"076": "3caa5c33112c923ec5de653971fa1268897874a5ea1e37a52aec172291cbb4b2",
                    "077": "461810d67d58ed7941263f5d0b7d95e2d3dbb258e1842f7a119f0478ed933598",
                    "080": "f7711bb0f1a14f9f7f415f84d905b6c622e0cef47cb40b98d719bf23d59ffcfe"}
        expected["recipe7"] = expected["080"]
        expected["windward7"] = "1c1013bf1f61decc61d56aa3dbd70d2e24e7b20c8c23d7eb9a582d02c7470576"
        survey = (root/LimbTrial.TARGET).read_text(encoding="utf8")
        if LimbTrial.digest(survey.encode()) == LimbTrial.PARTIAL[LimbTrial.TARGET]:
            expected["windward7"] = "5cb8926f1897833a81756457578ddabd0d02fe0d33713d95606842c3fb5ee1e5"
        version = patch.stage.verify_sources(root)
        stage = ("d8f48211a4cc82dfa541e6f0393a194a40f3ce17547fbc2f2962b9c31ab8d047" if original_observer(root)
                 else "0f2227c9321064dd2cc5e178c1891cb830838a15dd0d99ac83e827852b69f451")
        for delta, expected in (
                (patch.stage.patch(root), stage),
                (LimbTrial.patch(root), expected[version])):
            self.assertEqual(sha256(delta.encode()).hexdigest(), expected)
            subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                           cwd=root, input=delta.encode(), timeout=10, check=True)

    def test_per_boot_control_requires_the_revised_survey(self):
        key = "Tools/WaterContact.py"
        self.assertNotEqual(LimbTrial.PARTIAL[key], LimbTrial.BOOT[key])
        for source in (LimbTrial.WINDWARD, LimbTrial.BANK7, LimbTrial.PINS):
            self.assertNotIn({**source, key: LimbTrial.BOOT[key]}, LimbTrial.ARMS)
        self.assertIn(LimbTrial.BOOT, LimbTrial.ARMS)
        self.assertIn(LimbTrial.SLOPE, LimbTrial.ARMS)
        for source in (LimbTrial.WINDWARD, LimbTrial.PARTIAL, LimbTrial.BANK7):
            self.assertNotIn({**source, LimbTrial.BANK: LimbTrial.SLOPE[LimbTrial.BANK]}, LimbTrial.ARMS)

    def test_signed_limb_excludes_wake_trials(self):
        text = ("LogInit: Command Line: -FootSurvey -LegAudit -StepReview -CheckLimbAdvance "
                "-Deterministic -fps=60 -SteeringAudit -CoastShots -OutletSaved\n"
                "GENESIS_FORD dry t=63.5\n"
                "GENESIS_LIMB_ADVANCE comparisons=7148 max_error_rad=0.000010000\n"
                "GENESIS_FORD continuous=3574 peak_rad=0.168335\n"
                "GENESIS_CONTACT_SURVEY PASS\nLog file closed,")
        with mock_patch.object(LimbTrial.Sleeve, "check", return_value="synthetic"):
            self.assertIn("comparisons=7148", LimbTrial.receipt(text))
            for control in (" -SurveyWakeGainOff", " -SurveyWakePartial", "\nGENESIS_WAKE_TRIAL low gain=0.312500",
                            " -SurveyFlatLimb", "\nGENESIS_LIMB_SLOPE trial=0"):
                with self.assertRaises(ValueError):
                    LimbTrial.receipt(text.replace("-OutletSaved", "-OutletSaved"+control))

    def test_trial(self):
        delta = patch.patch()
        self.assertEqual(delta.count("--- a/"), 9)
        root = patch.stage.ObserverPatch.ViewTrial.ROOT
        digest = ("c5ada0ec5fc9768bc7c05b8b436ca1f91f1867d0aaa8921522ce6fae8e561eb1" if original_observer(root)
                  else "4c9856ffa211a5f871fc61dd180f3ff71a4ed2ec556f4984c7b72c4c19844632")
        self.assertEqual(sha256(delta.encode()).hexdigest(), digest)
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                       cwd=root, input=delta.encode(), timeout=10, check=True)
        for name in patch.PATHS:
            source = (root/name).read_text(encoding="utf8")
            with self.assertRaises(ValueError):
                patch.generate(name, source+" ")
            changed = patch.generate(name, source)
            if name == patch.stage.KeyPatch.ISLAND:
                def offsets(data):
                    return [i for i, line in enumerate(data.splitlines()) if "GENERATED_BODY" in line]
                self.assertTrue(offsets(source))
                self.assertEqual(offsets(source), offsets(changed))
            if name == patch.BUILD:
                self.assertLess(changed.index("MeadowRecorder.Reset()"), changed.index("MeadowTiles.Reset()"))
            if name == patch.stage.MEADOW:
                self.assertLess(changed.index("Recorder->Record"), changed.index("if (Plants.IsEmpty()) return;"))
                self.assertLess(changed.index("Batch->InstancingRandomSeed="), changed.rindex("Recorder->Record"))
                self.assertLess(changed.rindex("Recorder->Record"), changed.index("Batch->RegisterComponent();"))

    def test_arm(self):
        Receipt.control(FLAGS, True, True, True, True)
        for name in ("-PerceptionPlants", "-PerceptionStages", "-PerceptionKeys", "-ViewAudit"):
            for bad in (FLAGS.replace(name, ""), FLAGS+" "+name):
                with self.assertRaises(ValueError):
                    Receipt.control(bad, True, True, True, True)
        with self.assertRaises(ValueError):
            Receipt.control(FLAGS, True, True, True)
        with self.assertRaises(ValueError):
            Receipt.verify(*sample(), True, True, True)
        with self.assertRaises(ValueError):
            result(*fixture())
        uid = "a"*32
        data = ("EVENTS,FrameTime\n"+",17\n"*14+"EVENTS,FrameTime\n"
                "[HasHeaderRowAtEnd],1,[csvid],"+uid+",[csvmaxfilebytesreached],0,[commandline],"+FLAGS+"\n")
        Receipt.read_profile(io.StringIO(data), uid, True, True, True, True)
        with self.assertRaises(ValueError):
            Receipt.read_profile(io.StringIO(data.replace("-PerceptionPlants", "")), uid, True, True, True, True)

    def test_partition(self):
        log, header, rows = sample()
        report = result(log, header, rows)
        self.assertEqual(report["mode"], "plants")
        for role in ("host", "peer"):
            data = report[role]["plants"]
            self.assertEqual((data["exact"], data["count_changed"], data["state"]), (1, 1, "mismatch"))
            self.assertIsNone(data["reusable"])
            self.assertIsNone(data["saved_us"])
        one = log.replace("returned=2", "returned=1")
        self.assertEqual(result(one, header, rows)["host"]["plants"]["state"], "observed")
        missing = one.replace("exact=1", "exact=0").replace("missing=0", "missing=1")
        self.assertEqual(result(missing, header, rows)["host"]["plants"]["state"], "unavailable")
        mixed = log.replace("same=1", "same=2").replace("missing=0", "missing=1").replace(
            "matched_plants=5", "matched_plants=12")
        self.assertEqual(result(mixed, header, rows)["host"]["plants"]["state"], "partial")
        zero = one.replace("returned=1 same=1", "returned=0 same=0").replace(
            "matched_plants=5", "matched_plants=0").replace("exact=1", "exact=0")
        self.assertEqual(result(zero, header, rows)["peer"]["plants"]["state"], "unavailable")

    def test_corruption(self):
        log, h, rows = sample()
        for old, new in ((PLANT, PLANT+"\n"+PLANT), (PLANT, ""), (PLANT, PLANT.replace("host", "peer")),
                         (PLANT+"\n"+STAGE, STAGE+"\n"+PLANT), ("n=4 exact", "n=5 exact"),
                         ("changed=0", "changed=1"), ("exact=1", "exact=0"), ("missing=0", "missing=-1"),
                         ("exact=1 changed=0 missing=0 oversize=0", "exact=0 changed=0 missing=0 oversize=1")):
            with self.subTest(new=new), self.assertRaises(ValueError):
                result(log.replace(old, new, 1), h, rows)

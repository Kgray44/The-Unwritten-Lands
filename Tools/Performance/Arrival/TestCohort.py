import json
from pathlib import Path
import tempfile
import unittest

from . import Cohort
from .TestArrival import capture, line

CMD = ('LogInit: Command Line: -unattended -NoSound -nosplash -RenderOffscreen -MeadowAudit '
       '-ResX=1280 -ResY=720 -Windowed -UserDir="PRIVATE path" -SaveToUserDir -abslog=REDACTED '
       '-benchmark -fps=60 -seconds=4 -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="Input.+key W"')


def fixture(minute):
    events = list(capture())
    events[3] = CMD
    end = events.index(line(6000, "LogCore: Engine exit requested"))
    events[end:end] = [line(2000, "LogCharacterMovement: FindFloor: BP_ThirdPersonCharacter_C_12 "
                                 f"at location X={i*7} Y=0 Z=963") for i in range(40, 240)]
    miss = "LogRHI: Encountered a new compute PSO: 99117722 (PSOPrecacheState: Missed)"
    events.insert(-5, line(3000, miss))
    events.insert(-5, line(3111, miss.replace("99117722", "11228899")).replace("[  3]", "[106]"))
    events.insert(-4, line(6001, miss.replace("99117722", "22222222")))
    return "\n".join(events).replace("-13.03.", "-13."+minute+".")


class TestCohort(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.a, self.b = (Path(temp.name) / name for name in ("a.log", "b.log"))
        self.a.write_text(fixture("03"), encoding="utf-8")
        self.b.write_text(fixture("04"), encoding="utf-8")

    def test_private_overlap_windows(self):
        self.b.write_text(fixture("04").replace("12345678", "12345679"), encoding="utf-8")
        result = Cohort.audit([self.b, self.a])
        self.assertEqual(result["unique_before_exit"]["graphics"]["common"], 0)
        self.assertEqual(result["unique_before_exit"]["graphics"]["union"], 2)
        self.assertEqual(result["unique_before_exit"]["compute"]["common"], 2)
        self.assertEqual(result["windows"]["motion_through_3"]["compute"]["common"], 1)
        self.assertEqual(result["windows"]["motion_after_3"]["compute"]["common"], 1)
        self.assertEqual(result["duplicates_within_launch"], 2)
        self.assertEqual(result["first_late_frame"]["median"], 106)
        self.assertEqual(result["first_late_ms_from_init"]["min"], 2811)
        self.assertEqual(result["exit_bands"], 0)
        self.assertIsNone(result["warning_to_pre_exit_ms"])
        for private in ("1234567", "PRIVATE", "REDACTED", "99117722", "2026.", ".log"):
            self.assertNotIn(private, json.dumps(result))

    def test_independent_launches(self):
        for paths in ([self.a], [self.a]*33, [self.a, self.a]):
            with self.assertRaises(ValueError):
                Cohort.audit(paths)
        self.b.write_text(fixture("03").replace("12345678", "12345679"))
        with self.assertRaises(ValueError):
            Cohort.audit([self.a, self.b])

    def test_no_recurrence_without_compatible_messages(self):
        for old, new in (("Missed", "Unknown"), ("Development", "Shipping"),
                         ("-fps=60", "-fps=30"), ("-benchmark", "-benchmark -extra"),
                         ("61469031", "61469123"), ("[106]", "[241]"), ("03:111", "01:100"),
                         ("X=1673", "X=1000")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.b.write_text(fixture("04").replace(old, new))
                Cohort.audit([self.a, self.b])

    def test_missing_late_messages_have_no_invented_frame(self):
        for minute, p in (("03", self.a), ("04", self.b)):
            p.write_text(fixture(minute).replace("[106]", "[  3]"))
        result = Cohort.audit([self.a, self.b])
        self.assertEqual(result["late_launches"], 0)
        self.assertIsNone(result["first_late_frame"])

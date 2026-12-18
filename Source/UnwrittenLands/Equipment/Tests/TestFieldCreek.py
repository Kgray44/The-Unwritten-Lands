"""Synthetic receipts for the creek checker only. Never game evidence."""
import unittest
from CheckFieldCreek import transfers, cadence


class TestCreek(unittest.TestCase):
    receipt = """-FieldReadback -FieldReference
FIELD_REFERENCE pixels=557700 different=0
FIELD_TIME cancelled samples=8
FIELD_TIME view changed
FIELD_TIME cancelled samples=5
FIELD_CREEK motion cancelled
Tracing Screenshot
FIELD_TRANSFER sent=110 received=110 checks=225 staged=2230800 issueMs=1.100 mapMaxMs=1.345 sampleMaxMs=2.023 deliveryMaxMs=57.645
FIELD_TIME duration=10
FIELD_DEVELOP worker=1 ok=1
Tracing Screenshot
FIELD_RESTORED creek
FIELD_WALK distance=155.5"""

    def test_slate_ticks(self):
        row = "-FieldReadback FIELD_CADENCE ticks=500 p50=15.3 p95=18 p99=30 worst=39 over33=3"
        self.assertEqual(cadence(row),(500,15.3,18,30,39,.006))
        for bad in ("-FieldReadback",row.replace("over33=3","over33=0"),row.replace("p95=18","p95=37")):
            with self.assertRaises((ValueError,AssertionError)):
                cadence(bad)

    def test_single_staging_image(self):
        self.assertEqual(transfers(self.receipt,110,557700),(.01,1.345,2.023,57.645))

    def test_reject_incomplete_or_misordered(self):
        for old,new in (("different=0","different=1"),("pixels=557700","pixels=557699"),
                        ("received=110","received=109"),("worker=1","worker=0"),("checks=225","checks=108"),
                        ("staged=2230800","staged=4461600"),("mapMaxMs=1.","mapMaxMs=101."),
                        ("-FieldReference",""),("samples=5","samples=0"),
                        ("FIELD_TIME view changed",""),("FIELD_RESTORED creek",""),
                        ("FIELD_TRANSFER","FIELD_TIME duration=10 FIELD_TRANSFER"),
                        ("-FieldReadback",""),("FIELD_REFERENCE","FIELD_REFERENCE FIELD_REFERENCE")):
            with self.subTest(old=old), self.assertRaises((AssertionError,ValueError)):
                transfers(self.receipt.replace(old,new),110,557700)

    def test_no_silent_fallback(self):
        old = "FIELD_TIME cancelled samples=8"
        self.assertIsNone(transfers(old,109,557700))
        with self.assertRaises(AssertionError):
            transfers("-FieldReadback -FieldReference "+old,109,557700)

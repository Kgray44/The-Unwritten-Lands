import unittest

from Tools.WadingReview import releases, sheet_totals


SAMPLE = """GENESIS_BOW_QUEUE count=18 weight=1.000
GENESIS_BOW frame=123 released=8 cancelled=0
GENESIS_BOW frame=124 released=9 cancelled=0
GENESIS_RETURN nearby=1 feet_cm=-146.5
GENESIS_BOW frame=125 released=0 cancelled=1"""


class WadingReview(unittest.TestCase):
    def test_two_worlds(self):
        host = "GENESIS_SHEET_TOTAL mode=2 queued=0 released=0 cancelled=0 pending=0"
        peer = "GENESIS_SHEET_TOTAL mode=3 queued=32 released=24 cancelled=6 pending=2"
        pair = host+"\n"+peer
        self.assertEqual(sheet_totals(pair, {2, 3})[3], (32, 24, 6, 2))
        for invalid in (host, pair+"\n"+peer, pair.replace("pending=2", "pending=0"), pair.lower()):
            with self.assertRaises(ValueError):
                sheet_totals(invalid, {2, 3})

    def test_drops(self):
        self.assertEqual(releases(SAMPLE), dict(queued=18, released=17, cancelled=1, release_frames=2))

    def test_missing_duplicate_late_or_cancelled_early(self):
        for before, after in (("count=18", "count=19"), ("frame=124", "frame=123"),
                              ("released=0 cancelled=1", "released=1 cancelled=0"),
                              ("released=8 cancelled=0", "released=7 cancelled=1"),
                              ("nearby=1", "nearby=0"), ("count=18", "count=17")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                releases(SAMPLE.replace(before, after))

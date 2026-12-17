import unittest
from . import LensEvidence as lens

HOST = "GENESIS_JET_LENS view=host wet=0.6280 flow=0.28172 dry=0.23207"
PEER = "GENESIS_JET_LENS view=peer wet=0.6270 flow=0.28164 dry=0.23207"
END = "Capture Ended. Writing CSV"
SAMPLE = "\n".join([END, HOST, "GENESIS_LENS view=host", PEER, "GENESIS_LENS view=peer"])


class WetLens(unittest.TestCase):
    def test_foam_belongs_to_matching_views_after_stop(self):
        a = "GENESIS_FOAM_LENS view=host runoff=0.6281 join=0.9400"
        b = "GENESIS_FOAM_LENS view=peer runoff=0.6270 join=0.9400"
        text = SAMPLE.replace(HOST, a+"\n"+HOST).replace(PEER, b+"\n"+PEER)
        self.assertEqual(lens.runoff(text, outlet_saved=True)["host"]["foam_join"], .94)
        for old, new in ((a, ""), (b, b+"\n"+b), (a, b), ("0.6281", "0.6282"),
                         ("0.9400", "0.0000"), ("0.9400", "1.0001"), ("0.9400", "0.9000"),
                         (END+"\n"+a, a+"\n"+END), (a+"\n"+HOST, HOST+"\n"+a)):
            with self.assertRaises(ValueError):
                lens.runoff(text.replace(old, new, 1), outlet_saved=True)
        with self.assertRaises(ValueError):
            lens.runoff(a+"\n"+b, outlet_saved=True)

    def test_shared_rate(self):
        r = lens.runoff(SAMPLE, outlet_saved=True)
        self.assertEqual(r["peer"]["flow_m3_s"], .28164)
        self.assertEqual(r["host"]["dry_m3_s"], r["peer"]["dry_m3_s"])
        self.assertIsNone(lens.runoff(END, outlet_saved=True))
        self.assertIsNone(lens.runoff(END))
        with self.assertRaises(ValueError):
            lens.runoff(SAMPLE)

    def test_reject_inconsistent_misordered_or_missing(self):
        for before, after in ((HOST, ""), (PEER, ""), (HOST, PEER), (END, HOST+"\n"+END),
                              (END+"\n"+HOST, HOST+"\n"+END), ("0.6280", "1.0001"),
                              ("0.28172", "0.28165"), ("0.23207", "0.23205"),
                              ("0.28164", "0.28164 extra"), ("0.28164", "NaN"),
                              ("GENESIS_LENS view=peer", "GENESIS_LENS view=host")):
            with self.subTest(after=after), self.assertRaises(ValueError):
                lens.runoff(SAMPLE.replace(before, after), outlet_saved=True)

import unittest
from . import LensEvidence as lens

HOST = "GENESIS_JET_LENS view=host wet=0.6280 flow=0.28172 dry=0.23207"
PEER = "GENESIS_JET_LENS view=peer wet=0.6270 flow=0.28164 dry=0.23207"
END = "Capture Ended. Writing CSV"
SAMPLE = "\n".join([END, HOST, "GENESIS_LENS view=host", PEER, "GENESIS_LENS view=peer"])


class WetLens(unittest.TestCase):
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

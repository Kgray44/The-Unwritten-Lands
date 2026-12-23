import unittest
from LivingAirQualification import hitch_evidence

class HitchReceipts(unittest.TestCase):
    def test_actual_frame_in_requested_window(self):
        s="LIVING_HITCH_INJECT requested=0.500\nLIVING_AIR_HITCH native_dt=0.526 accepted=0.125\nLIVING_HITCH_RECOVERED requested=0.500"
        self.assertEqual(hitch_evidence(s,.5),.526)
        self.assertIsNone(hitch_evidence(s,.25))
    def test_missing_clamped_or_outside_not_evidence(self):
        s="LIVING_HITCH_INJECT requested=0.250\nLIVING_AIR_HITCH native_dt=0.125 accepted=0.125\nLIVING_HITCH_RECOVERED requested=0.250"
        self.assertIsNone(hitch_evidence(s,.25))
        self.assertIsNone(hitch_evidence("LIVING_AIR_HITCH native_dt=0.259\n"+s,.25))
        self.assertIsNone(hitch_evidence(s+"\nLIVING_AIR_HITCH native_dt=0.259",.25))
        self.assertIsNone(hitch_evidence(s.replace("0.125 accepted","1.250 accepted"),.25))

if __name__=="__main__":unittest.main()

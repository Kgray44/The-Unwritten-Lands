import unittest
from LivingAirQualification import hitch_evidence,expedition_evidence,distinct_landings

class HitchReceipts(unittest.TestCase):
    def test_actual_frame_in_requested_window(self):
        s="LIVING_HITCH_INJECT requested=0.500\nLIVING_AIR_HITCH native_dt=0.526 accepted=0.125\nLIVING_HITCH_RECOVERED requested=0.500"
        self.assertEqual(hitch_evidence(s,.5),.526)
        self.assertIsNone(hitch_evidence(s,.25))
        self.assertIsNone(hitch_evidence(s.replace("requested=0.500","requested=0.250"),.25))
    def test_missing_clamped_or_outside_not_evidence(self):
        s="LIVING_HITCH_INJECT requested=0.250\nLIVING_AIR_HITCH native_dt=0.125 accepted=0.125\nLIVING_HITCH_RECOVERED requested=0.250"
        self.assertIsNone(hitch_evidence(s,.25))
        self.assertIsNone(hitch_evidence("LIVING_AIR_HITCH native_dt=0.259\n"+s,.25))
        self.assertIsNone(hitch_evidence(s+"\nLIVING_AIR_HITCH native_dt=0.259",.25))
        self.assertIsNone(hitch_evidence(s.replace("0.125 accepted","1.250 accepted"),.25))

class ExpeditionReceipts(unittest.TestCase):
    def trial(self,branch,x):
        return f"LIVING_EXPEDITION_START spawn_local=(0.00,0.00) goal_local=(30.00,0.00) route_m=42.28 launch_yaw=90.00 branch={branch}\nLIVING_EXPEDITION_WALK PASS distance_m=43.0 normal_input=1 teleport=0\nLIVING_EXPEDITION_DESTINATION local_m=({x},40.000,0.000) branch={branch} turn_completed={branch}\nLIVING_EXPEDITION PASS"
    def test_two_distinct_intentional_landings_same_launch(self):
        a=expedition_evidence(self.trial(0,10));b=expedition_evidence(self.trial(1,25));self.assertTrue(distinct_landings(a,b));self.assertFalse(distinct_landings(a,a));self.assertFalse(distinct_landings(a,expedition_evidence(self.trial(1,12))))
    def test_no_rescue_or_missing_walk(self):
        s=self.trial(0,10);self.assertIsNone(expedition_evidence(s.replace("LIVING_EXPEDITION PASS","GENESIS_RETURN nearby=1\nLIVING_EXPEDITION PASS")));self.assertIsNone(expedition_evidence(s.replace("teleport=0","teleport=1")))

if __name__=="__main__":unittest.main()

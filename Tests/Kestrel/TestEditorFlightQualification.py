import pathlib
import sys
import unittest
from unittest.mock import patch
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"Tools"))
import EditorFlightQualification as E

class EarlyFlightGateTest(unittest.TestCase):
    def test_stall_straight_bank_witnesses(self):
        template="LIVING_STALL_WITNESS turn={} release=1 bank_release={} after_s=3.4 zero_s=.2 alpha_max=40.1 bank_max={} recovery_s=.01 vertical_air=.4 range_m=30"
        # Exact production logs include leading zeros. 
        self.assertTrue(E.flight_metrics("LivingStallStraight",template.format(0,0,1)))
        self.assertTrue(E.flight_metrics("LivingStallBank",template.format(1,1,20)))
        self.assertIsNone(E.flight_metrics("LivingStallBank",template.format(1,0,20)))
        self.assertIsNone(E.flight_metrics("LivingStallStraight",template.format(0,0,1).replace("zero_s=.2","zero_s=.7")))
    def test_swoop_and_high_dive_requires_actual_climb_speed_and_contact(self):
        row="LIVING_SWOOP PASS rise_m=1.3 climb_ms=2.1 speed_before=25.0 speed_min=22.5 dry_landing=1"
        self.assertTrue(E.flight_metrics("LivingSwoop",row))
        self.assertIsNone(E.flight_metrics("LivingHighDive",row))
        self.assertTrue(E.flight_metrics("LivingHighDive",row.replace("25.0","42.0")))
        self.assertIsNone(E.flight_metrics("LivingSwoop",row.replace("dry_landing=1","dry_landing=0")))
    def test_source_plan_rejects_missing_modes(self):
        with patch.object(E.subprocess,"check_output",return_value='TEXT("Cruise")'):
            self.assertFalse(E.source_has_plan("a"*40))
        all_modes=" ".join('TEXT("'+m+'")' for _,m,_ in E.PLAN if m)
        with patch.object(E.subprocess,"check_output",return_value=all_modes):
            self.assertTrue(E.source_has_plan("a"*40))
    def test_exact_editor_receipt_full_required(self):
        job={"id":1,"sha":"a"*40}
        identity={"editor_dll_sha256":"b"*64}
        proof=dict(id=1,sha=job["sha"],runtime="editor_game",identity=identity,results=[
            dict(name=n,status="pass",exit=0,runtime="editor_game",token=t,flight_metrics={"witness":True}) for n,_,t in E.PLAN])
        with patch.object(E.Q,"valid_natural_receipt",return_value=True):
            self.assertTrue(E.proof_passed(job,proof,identity))
            self.assertFalse(E.proof_passed(job,proof,{"editor_dll_sha256":"c"*64}))
            proof["results"][0]["runtime"]="package"
            self.assertFalse(E.proof_passed(job,proof,identity))
            proof["results"][0]["runtime"]="editor_game"
            proof["results"].pop()
            self.assertFalse(E.proof_passed(job,proof,identity))
if __name__=="__main__":unittest.main()

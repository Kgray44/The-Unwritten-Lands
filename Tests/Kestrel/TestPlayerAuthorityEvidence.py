import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Kestrel"))
from PlayerAuthorityEvidence import bank_witness,swoop_witness,cruise_dive_witness,wall_scope_hitch


def bank_trace(dip=False,drift=False):
    rows=[]
    for i in range(51):
        bank=min(43.,i*4.3)
        if dip and i==30:bank=14.
        rows.append(f"KESTREL_PLAYER_BANK_SAMPLE phase=hold time={i*.05:.3f} bank={bank:.2f} risk=.8 stall=1 speed=9.5 risk_seconds={max(0,i-8)*.05:.3f}")
    for i in range(1,21):
        rows.append(f"KESTREL_PLAYER_BANK_SAMPLE phase=reverse time={2.5+i*.05:.3f} bank={43-i*3.8:.2f} risk=.8 stall=1 speed=9.5 risk_seconds=2.1")
    for i in range(1,14):
        b=-33. if not drift or i<9 else -19.
        rows.append(f"KESTREL_PLAYER_BANK_SAMPLE phase=release time={3.5+i*.05:.3f} bank={b:.2f} risk=.8 stall=1 speed=9.5 risk_seconds=2.1")
    return "\n".join(rows)+"\nKESTREL_PLAYER_BANK PASS"


def step(i,s,z,vz):
    vx=(s*s-vz*vz)**.5
    return f"LIVING_SWOOP_SAMPLE time={i*.01:.6f} altitude_m={z:.5f} velocity_ms=({vx:.5f},0.00000,{vz:.5f}) airspeed_ms={s:.5f} held=1"


def dive_trace(rows):
    return "LIVING_SWOOP_INPUT airspeed=25 sink=-6 height=100\n"+"\n".join(step(*r) for r in rows)+"\nLIVING_SWOOP_RECOVERY rise_m=4\nLIVING_SWOOP PASS\nLIVING_CALM PASS"


class AuthorityEvidence(unittest.TestCase):
    def test_real_shape_held_reversed_released(self):
        self.assertIsNotNone(bank_witness(bank_trace()))
    def test_historical_mid_command_override_despite_recovered_peak(self):
        self.assertIsNone(bank_witness(bank_trace(dip=True)))
    def test_release_drift(self):
        self.assertIsNone(bank_witness(bank_trace(drift=True)))
    def test_pass_marker_alone_and_missing_samples(self):
        self.assertIsNone(bank_witness("KESTREL_PLAYER_BANK PASS"))
        self.assertIsNone(bank_witness(bank_trace().replace("phase=release","phase=reverse")))
    def test_same_sample_climb_and_retained_speed(self):
        self.assertIsNotNone(swoop_witness(dive_trace([(10,26,100,-6),(20,24,98,-2),(30,20,99,2),(40,17,102,3)])))
    def test_tiny_swoop_is_not_pass(self):
        self.assertIsNone(swoop_witness(dive_trace([(10,26,100,-6),(20,24,98,-2),(30,20,98.2,2),(40,17,98.8,3)])))
    def test_speed_and_altitude_cannot_be_from_separate_samples(self):
        self.assertIsNone(swoop_witness(dive_trace([(10,26,100,-6),(20,24,98,-2),(30,20,99,2),(40,9,102,3)])))
    def test_no_free_energy(self):
        self.assertIsNone(swoop_witness(dive_trace([(10,26,100,-6),(20,24,98,-2),(30,23,99,2),(40,24,103,3)])))
    def test_sparse_or_nonmatching_sample_is_not_pass(self):
        exact=dive_trace([(10,26,100,-6),(20,24,98,-2),(30,20,99,2),(40,17,102,3)])
        self.assertIsNone(swoop_witness(exact.replace("LIVING_SWOOP_SAMPLE","KESTREL_PRACTICE")))
        self.assertIsNone(swoop_witness(exact.replace("airspeed_ms=17.00000","airspeed_ms=25.00000")))
        self.assertIsNone(swoop_witness(exact.replace("held=1","held=0")))
    def test_fresh_deliberate_dive_required(self):
        text="KESTREL_CRUISE_DIVE release_launch_W=1 stable_s=3.05 height_m=45.0\nKESTREL_CRUISE_DIVE_INPUT fresh_W=1 pitch_deg=-2.0 airspeed_ms=16.0\nKESTREL_CRUISE_DIVE_WITNESS flap_deg=-13.2 pitch_deg=-6.2 airspeed_ms=17.4\nKESTREL_CRUISE_DIVE_RECOVERY pilot_released=1 pitch_deg=-5.9"
        self.assertIsNotNone(cruise_dive_witness(text))
        self.assertIsNone(cruise_dive_witness(text.replace("fresh_W=1","fresh_W=0")))
        self.assertIsNone(cruise_dive_witness(text.replace("flap_deg=-13.2","flap_deg=-2.6")))
    def test_post_hitch_dive_requires_final_stable_landing(self):
        text="LIVING_HITCH_RECOVERED requested=0.250 open=1.000 speed=4.0\nKESTREL_CRUISE_DIVE release_launch_W=1 stable_s=2.78 height_m=45.0 loaded_s=3.05\nKESTREL_CRUISE_DIVE_INPUT fresh_W=1 pitch_deg=-2.0 airspeed_ms=16.0\nKESTREL_CRUISE_DIVE_WITNESS flap_deg=-13.2 pitch_deg=-6.2 airspeed_ms=17.4\nKESTREL_CRUISE_DIVE_RECOVERY pilot_released=1 pitch_deg=-5.9\nKESTREL_CRUISE landing seconds=19.45 loaded=18.98 stable=10.0\nLIVING_HITCH_PASS requested=0.250 landed_and_restored=1"
        self.assertIsNotNone(cruise_dive_witness(text))
        for old,new in (("loaded_s=3.05","loaded_s=2.05"),("stable=10.0","stable=2.99"),("LIVING_HITCH_RECOVERED","LIVING_HITCH_MISSING"),("landed_and_restored=1","landed_and_restored=0")):
            self.assertIsNone(cruise_dive_witness(text.replace(old,new)))
    def test_wall_scope_does_not_claim_uncapped_component(self):
        actual=dict(status="unqualified",exit=0,wall_hitch_verified=True,native_hitch_seconds=None,
                    wall_hitch_evidence=dict(wall_s=.500753,component_s=.400,accepted_s=.125,world_cap_s=.400,engine_capped=True))
        text="LIVING_HITCH_PASS requested=0.500 landed_and_restored=1"
        self.assertTrue(wall_scope_hitch(actual,text,.5))
        self.assertEqual(actual["status"],"unqualified")
        self.assertIsNone(actual["native_hitch_seconds"])
        self.assertFalse(wall_scope_hitch(actual,text.replace("landed_and_restored=1","landed_and_restored=0"),.5))
        actual["wall_hitch_evidence"]["wall_s"]=.450
        self.assertFalse(wall_scope_hitch(actual,text,.5))
    def test_high_dive_has_distinct_speed_and_rise_floor(self):
        self.assertIsNone(swoop_witness(dive_trace([(10,26,100,-6),(20,24,98,-2),(30,20,99,2),(40,17,102,3)]),high_dive=True))
        self.assertIsNotNone(swoop_witness(dive_trace([(10,42,100,-10),(20,39,95,-4),(30,32,97,4),(40,25,104,5)]),high_dive=True))

if __name__=="__main__":unittest.main()

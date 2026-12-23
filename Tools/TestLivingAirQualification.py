import unittest
from LivingAirQualification import hitch_evidence,wall_hitch_evidence,classify_hitch,expedition_evidence,distinct_landings,stage_diagnostics_allowed,run_one,thin_obstacle_evidence,frame_rate_evidence,diagnostic_modes,NATIVE_MODES,thermal_cue_evidence
from PracticeQualification import retryable_flare_route, PLANS, flare_success
from types import SimpleNamespace
from pathlib import Path
from unittest.mock import patch,Mock

class HitchReceipts(unittest.TestCase):
    def test_wall_and_raw_step_separate(self):
        s="LIVING_HITCH_INJECT requested=0.500\nLIVING_HITCH_WALL actual=0.501 world_cap=0.400 dilation=1.000\nLIVING_AIR_HITCH native_dt=0.400 accepted=0.125\nLIVING_HITCH_RECOVERED requested=0.500"
        self.assertIsNone(hitch_evidence(s,.5));self.assertTrue(wall_hitch_evidence(s,.5)["engine_capped"])
        self.assertEqual(classify_hitch({"status":"pass"},s,.5)["status"],"unqualified")
        self.assertTrue(classify_hitch({"status":"pass"},s,.5)["wall_hitch_verified"])
        self.assertEqual(classify_hitch({"status":"fail"},s,.5)["status"],"fail")
        for bad in (s.replace("0.501","0.251"),s.replace("world_cap=0.400","world_cap=0.800"),s.replace("accepted=0.125","accepted=0.300"),s.replace("dilation=1.000","dilation=0.500")):
            self.assertIsNone(wall_hitch_evidence(bad,.5))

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

class StagedDiagnosticAuthorization(unittest.TestCase):
    def test_explicit_bounded_suite_and_default(self):
        self.assertEqual(diagnostic_modes({}),("ridge","thermal"))
        self.assertEqual(diagnostic_modes({"living_air_diagnostic_modes":list(NATIVE_MODES)}),NATIVE_MODES)
        for invalid in (["hitch250","hitch250"],["arbitrary"],[],"ridge",[{}]):
            with self.assertRaises(ValueError):diagnostic_modes({"living_air_diagnostic_modes":invalid})

    def test_requires_exact_staged_candidate_and_explicit_opt_in(self):
        job={"id":42,"sha":"abc","living_air_diagnostics":True};prior={"id":41};
        fake=SimpleNamespace(D_ONLY=True,ACTIVE="active",LATEST="latest",load=lambda key:{"active":job,"latest":prior}[key])
        self.assertTrue(stage_diagnostics_allowed(job,fake));self.assertFalse(stage_diagnostics_allowed({**job,"living_air_diagnostics":False},fake));self.assertFalse(stage_diagnostics_allowed({**job,"sha":"other"},fake))
        fake.D_ONLY=False;self.assertFalse(stage_diagnostics_allowed(job,fake));fake.D_ONLY=True;prior["id"]=42;self.assertFalse(stage_diagnostics_allowed(job,fake))
    def test_receipt_marks_staged_diagnostic_and_uses_exact_sha(self):
        job={"id":42,"sha":"abc","living_air_diagnostics":True}; root=Path("D:/UnwrittenLands/Evidence/LivingAir-Portable")
        fake=SimpleNamespace(ROOT=root,LOG=root,player_window=Mock(),preflight=Mock(),write=Mock())
        with patch("LivingAirQualification.Q.phase",return_value={"status":"fail"}):
            self.assertEqual(run_one(job,fake,"ridge",staged=True)["status"],"fail")
        path,receipt=fake.write.call_args.args
        self.assertTrue(receipt["staged_diagnostic"]);self.assertEqual(receipt["sha"],"abc");self.assertIn("LivingAir-ridge",path.name)


class FlareRouteRetries(unittest.TestCase):
    def test_calm_first_and_final_native_receipt_required(self):
        self.assertEqual(next(x for x in PLANS if x[0]=="KestrelFlare")[2],"-GenesisKestrelProbe=FlareCalm")
        s="KESTREL_FLARE PASS explicit S input\nLIVING_CALM PASS samples=120 maximum_vertical_ms=0.000000 dry_descent=1\nKESTREL_NATIVE_PROBE PASS sustained controlled flight"
        self.assertTrue(flare_success(s,True))
        self.assertFalse(flare_success(s.replace("LIVING_CALM PASS","LIVING_CALM FAIL"),True))
        self.assertFalse(flare_success(s.replace("KESTREL_NATIVE_PROBE PASS","KESTREL_NATIVE_PROBE FAIL"),True))
        self.assertFalse(flare_success(s+"\nKESTREL_NATIVE_PROBE FAIL late failure",True))
        self.assertTrue(flare_success(s.replace("LIVING_CALM PASS","LIVING_CALM FAIL"),False))

    def test_only_actual_route_specific_failure_retries(self):
        s="KESTREL_FLARE selected_route ordinal=0 alternatives=3\nKESTREL_NATIVE_PROBE FAIL flare terrain-normal touchdown too hard or insufficient control max_lift=1200\nLogExit: Exiting."
        self.assertTrue(retryable_flare_route(s))
        for invalid in (s.replace("flare terrain-normal touchdown too hard or insufficient control","pilot transform wrong"), s+"\nFatal error",s+"\nGENESIS_SMOKE YIELD",s.replace("KESTREL_FLARE selected_route ordinal=0 alternatives=3","no route evidence")):
            self.assertFalse(retryable_flare_route(invalid))
    def test_real_wing_collision_may_retry_only_after_landing_input(self):
        s="\n".join((
            "KESTREL_FLARE selected_route ordinal=0 alternatives=3",
            "KESTREL_FLARE input S at height 4.91 speed 10.02",
            "KESTREL_WING_CONTACT sweep panel=3 actor=Island_0 component=HierarchicalInstancedStaticMeshComponent_2147482335 open=1.000 impact=V(X=4609.80, Y=631.84, Z=1061.33)",
            "KESTREL_FOLD proposal=1 pose_clear=0",
            "KESTREL_NATIVE_PROBE FAIL native manual flare not witnessed max_lift=1256.57",
            "LogExit: Exiting."))
        self.assertTrue(retryable_flare_route(s))
        self.assertFalse(retryable_flare_route(s.replace("KESTREL_WING_CONTACT sweep","KESTREL_WING_CONTACT overlap")))
        self.assertFalse(retryable_flare_route(s.replace("HierarchicalInstancedStaticMeshComponent_2147482335","CapsuleComponent")))
        self.assertFalse(retryable_flare_route(s.replace("KESTREL_FLARE input S","unrelated input")))
        self.assertFalse(retryable_flare_route(s.replace("KESTREL_FOLD proposal=1 pose_clear=0","undocumented fold")))
        self.assertFalse(retryable_flare_route(s.replace("native manual flare not witnessed","pilot transform wrong")))
        self.assertFalse(retryable_flare_route(s+"\nFatal error"))

class ThermalCueReceipts(unittest.TestCase):
    def test_requires_matched_existing_natural_slots_and_four_budget_captures(self):
        s="LIVING_CUE_PAIR matched=2 mean_delta_m=0.401 cold_total=0.100 warm_total=0.818 cold_thermal=0.000 warm_thermal=0.718 ridge=0.100 camera=V(0) natural_slots=1 replay_s=1\n"+"\n".join(f"LIVING_CUE_CAPTURE arm={i} warm={i%2} budget={24 if i<2 else 6} actual_file=1" for i in range(4))+"\nLIVING_CUE_NATIVE PASS"
        self.assertTrue(thermal_cue_evidence(s)["visual_review_required"])
        for bad in (s.replace("matched=2","matched=0"),s.replace("warm_thermal=0.718","warm_thermal=2.0"),s.replace("warm_total=0.818","warm_total=-0.1"),s.replace("arm=3","arm=4"),s.replace("natural_slots=1","natural_slots=0"),s.replace("budget=6","budget=24")):
            self.assertIsNone(thermal_cue_evidence(bad))

class ThinObstacleReceipts(unittest.TestCase):
    def test_requires_actual_sweep_of_named_fixture(self):
        a="LIVING_THIN_OBSTACLE_ARM actual=1 thickness_cm=2.0\nKESTREL_WING_CONTACT sweep panel=2 actor=LivingAirThinObstacle component=box\nLIVING_THIN_OBSTACLE_RESPONSE folded=1"
        self.assertTrue(thin_obstacle_evidence(a));self.assertFalse(thin_obstacle_evidence(a.replace("sweep","overlap")));self.assertFalse(thin_obstacle_evidence(a.replace("LivingAirThinObstacle","UnrelatedTree")))

class FrameRateReceipts(unittest.TestCase):
    def test_measured_component_rate_not_only_set_cap(self):
        log="\n".join(f"LIVING_AIR frame={i*10} valid=1 terrain=1 time={i*10/60:.3f} wind=(1,0,0)" for i in range(22))
        self.assertTrue(frame_rate_evidence(log,60)["verified_band"]);self.assertFalse(frame_rate_evidence(log,120)["verified_band"]);self.assertIsNone(frame_rate_evidence("t.MaxFPS=165",165))

if __name__=="__main__":unittest.main()

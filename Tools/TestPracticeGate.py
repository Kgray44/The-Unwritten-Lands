"""Staged practice proof must reject missing, failed, duplicated or stale results."""
import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import Mock,patch
import Retention
import PracticeQualification as Q
JOB={"id":42,"sha":"a"*40}
NAMES=["KestrelAtmosphere","KestrelCruise","KestrelFlare","KestrelNatural","KestrelBank","KestrelWearable","KestrelMouse","MaterialWrite","MaterialRead","KestrelFlight","KestrelLowJump","QuartermasterBank","QuartermasterResume","ArtisanBasket","ArtisanResume"]
def receipt(names=NAMES,sha=JOB["sha"],statuses=None):
    return {"id":42,"sha":sha,"results":[{"name":n,"status":s,"exit":0,"token":next((x[3] for x in Q.PLANS if x[0]==n),""),**({"natural_landing_verified":True,"natural_landing":{"candidate":1,"range_m":154.16,"airborne_seconds":13.54,"loaded_seconds":12.84,"rejected_attempts":1,"rescued_attempts":1,"unassisted":True}} if n=="KestrelNatural" else {})} for n,s in zip(names,statuses or ["pass"]*len(names))]}
class GateProof(unittest.TestCase):
    def test_exact_complete_proof_required(self):
        self.assertTrue(Q.proof_passed(JOB,receipt()))
        self.assertFalse(Q.proof_passed(JOB,receipt(NAMES[:-1])))
        self.assertFalse(Q.proof_passed(JOB,receipt([n for n in NAMES if n!="KestrelCruise"])))
        self.assertFalse(Q.proof_passed(JOB,receipt([*NAMES[:-1],NAMES[0]])))
        self.assertFalse(Q.proof_passed(JOB,receipt(sha="b"*40)))
        self.assertFalse(Q.proof_passed(JOB,receipt(statuses=["pass"]*(len(NAMES)-1)+["fail"])))
        self.assertFalse(Q.proof_passed(JOB,receipt(statuses=["pass"]*(len(NAMES)-1)+["yielded"])))
        bad=receipt();bad["results"][0]["exit"]=1
        self.assertFalse(Q.proof_passed(JOB,bad))
    def test_natural_landing_is_not_shore_rescue(self):
        start="LogTemp: Display: KESTREL_NATURAL candidate=0 start_local_m=(0,0,0)"
        start2=start.replace("candidate=0","candidate=1")
        rescue="LogTemp: Display: GENESIS_RETURN nearby=1 feet_cm=1980.5"
        rejected="LogTemp: Display: KESTREL_NATURAL rejected candidate=0 reason=insufficient natural glide or dry terrain contact"
        land="LogTemp: Display: KESTREL_NATURAL landing range_m=154.16 seconds=13.54 loaded_seconds=12.84"
        passed="LogTemp: Display: KESTREL_NATURAL PASS normal sprint/jump on natural terrain, loaded flight, dry terrain landing and fold"
        def log(*lines):return "\n".join(lines)
        self.assertTrue(Q.natural_landing_verified(log(start,land,passed)))
        self.assertTrue(Q.natural_landing_verified(log(start,rescue,rejected,start2,land,passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,rescue,land,passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,land,rescue,passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,passed)))
        self.assertFalse(Q.natural_landing_verified(log(land,passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,land.replace("154.16","4.07"),passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,land.replace("154.16","9"*400),passed)))
        self.assertFalse(Q.natural_landing_verified(log(start,land,passed,passed)))
        proof=receipt();next(r for r in proof["results"] if r["name"]=="KestrelNatural").pop("natural_landing_verified")
        self.assertFalse(Q.proof_passed(JOB,proof))
        proof=receipt();next(r for r in proof["results"] if r["name"]=="KestrelNatural")["natural_landing"]["range_m"]=4.07
        self.assertFalse(Q.proof_passed(JOB,proof))
        proof=receipt();next(r for r in proof["results"] if r["name"]=="KestrelNatural")["natural_landing"]["unassisted"]=False
        self.assertFalse(Q.proof_passed(JOB,proof))
    def test_natural_landing_receipt_contains_measured_trial(self):
        log="\n".join((
            "LogTemp: Display: KESTREL_NATURAL candidate=0 start_local_m=(0,0,0)",
            "LogTemp: Display: GENESIS_RETURN nearby=1 feet_cm=1980.5",
            "LogTemp: Display: KESTREL_NATURAL rejected candidate=0 reason=insufficient natural glide or dry terrain contact",
            "LogTemp: Display: KESTREL_NATURAL candidate=1 start_local_m=(0,0,0)",
            "LogTemp: Display: KESTREL_NATURAL landing range_m=154.16 seconds=13.54 loaded_seconds=12.84",
            "LogTemp: Display: KESTREL_NATURAL PASS normal sprint/jump on natural terrain, loaded flight, dry terrain landing and fold"))
        self.assertEqual(Q.natural_landing_evidence(log),{"candidate":1,"range_m":154.16,"airborne_seconds":13.54,"loaded_seconds":12.84,"rejected_attempts":1,"rescued_attempts":1,"unassisted":True})
        self.assertIsNone(Q.natural_landing_evidence(log.replace("candidate=1","candidate=0")))
    def test_staged_gate_behavior_and_exact_manifest(self):
        with TemporaryDirectory() as directory:
            root=Path(directory)
            slots=root/"Slots";slot=slots/"42";slot.mkdir(parents=True)
            evidence=root/"Evidence";evidence.mkdir()
            def write(p,value):p.write_text(json.dumps(value),encoding="utf8")
            def load(p):return json.loads(p.read_text(encoding="utf8"))
            active=root/"active.json";latest=root/"latest.json"
            write(active,JOB);write(latest,{"id":41,"sha":"b"*40})
            write(slot/"receipt.json",JOB)
            write(evidence/"042-files.json",Retention.manifest(slot))
            P=SimpleNamespace(D_ONLY=True,ACTIVE=active,LATEST=latest,LOG=evidence,SLOTS=slots,load=load,write=write,player_window=Mock())
            marker=evidence/"042-practice-gate.json"
            with patch.object(Q,"run_probes",return_value=receipt(statuses=["pass"]*(len(NAMES)-1)+["fail"])):
                self.assertFalse(Q.qualify_staged(JOB,P));self.assertFalse(marker.exists())
            with patch.object(Q,"run_probes",side_effect=[receipt(statuses=["yielded"]*len(NAMES)),receipt()]) as native:
                self.assertTrue(Q.qualify_staged(JOB,P));self.assertEqual(native.call_count,2);P.player_window.assert_called_once()
            self.assertTrue(Q.proof_passed(JOB,load(marker)))
            # Exact proof doesn't transfer onto modified stage bytes.
            (slot/"foreign.txt").write_text("unverified")
            with self.assertRaisesRegex(RuntimeError,"manifest"):
                Q.qualify_staged(JOB,P)
    def test_retry_requires_exact_native_hitch_and_bounded_fresh_attempt(self):
        prefix="LogTemp: Display: "
        data="\n".join([prefix+"KESTREL_FOLD unsafe frame delta=0.261",prefix+"KESTREL_NATIVE_PROBE FAIL wing never loaded or no physical lift", "LogExit: Exiting."])
        self.assertTrue(Q.frame_hitch_retryable("KestrelFlight",data,True,0))
        self.assertFalse(Q.frame_hitch_retryable("ArtisanBasket",data,True,0))
        self.assertFalse(Q.frame_hitch_retryable("KestrelFlight",data,False,0))
        self.assertFalse(Q.frame_hitch_retryable("KestrelFlight",data,True,1))
        self.assertFalse(Q.frame_hitch_retryable("KestrelFlight",data.replace("0.261","0.200"),True,0))
        self.assertFalse(Q.frame_hitch_retryable("KestrelFlight",data+"\nFatal error",True,0))
        self.assertFalse(Q.frame_hitch_retryable("KestrelFlight",data.replace("wing never loaded or no physical lift","arbitrary regression"),True,0))
        with TemporaryDirectory() as directory:
            root=Path(directory);engine=SimpleNamespace(ROOT=root,ACTIVE=root/"active",LATEST=root/"latest",load=Mock(return_value=JOB),player_window=Mock(),preflight=Mock())
            previous={"name":"KestrelFlight","status":"fail","retry_reason":"unsafe_frame_delta"}
            passed={"name":"KestrelFlight","status":"pass","exit":0,"token":"KESTREL_NATIVE_PROBE PASS"}
            history=[]
            with patch.object(Q,"phase",side_effect=[previous,previous,passed]) as native:
                result=Q.run_phase(JOB,engine,"KestrelFlight","Kestrel","-GenesisKestrelProbe","KESTREL_NATIVE_PROBE PASS","a",root/"Tests"/"WayfinderTest-Kestrel-42-a",True,history.append)
                self.assertEqual(result,passed);self.assertEqual(native.call_count,3);self.assertEqual(history,[previous,previous]);self.assertEqual(len({str(c.args[1]) for c in native.call_args_list}),3)
            with patch.object(Q,"phase",return_value=previous) as native:
                self.assertEqual(Q.run_phase(JOB,engine,"KestrelFlight","Kestrel","arg","token","b",root/"Tests"/"WayfinderTest-Kestrel-42-b",True,lambda r:None),previous)
                self.assertEqual(native.call_count,3)
            with patch.object(Q,"phase",return_value={"name":"KestrelFlight","status":"fail"}) as native:
                Q.run_phase(JOB,engine,"KestrelFlight","Kestrel","arg","token","c",root/"Tests"/"WayfinderTest-Kestrel-42-c",True,lambda r:None)
                native.assert_called_once()
    def test_stall_witness_uses_distinct_real_released_inputs(self):
        log="LIVING_STALL_WITNESS turn=1 release=1 bank_release=1 after_s=5.2 zero_s=0.05 alpha_max=24.2 bank_max=22.5 recovery_s=3.5 vertical_air=0.7 range_m=69.2\nLIVING_STALL_RECOVERY PASS"
        m=Q.stall_witness(log,True)
        self.assertIsNotNone(m)
        self.assertTrue(Q.valid_stall_receipt({"stall_witness":m},True))
        self.assertIsNone(Q.stall_witness(log,False))
        for old,new in (("release=1","release=0"),("bank_max=22.5","bank_max=1.0"),("zero_s=0.05","zero_s=0.8"),("vertical_air=0.7","vertical_air=0.0")):
            self.assertIsNone(Q.stall_witness(log.replace(old,new),True))
        self.assertEqual(len(Q.plans_for({**JOB,"stall_witness_gate":True})),len(Q.PLANS)+2)
        self.assertFalse(Q.proof_passed({**JOB,"stall_witness_gate":True},receipt()))
    def test_canonical_package_checks_before_latest_publish(self):
        from pathlib import Path
        s=Path(__file__).with_name("Package.py").read_text(encoding="utf8")
        gate=s.index("qualify_staged(job,")
        publish=s.index("write(LATEST, job)",gate)
        self.assertLess(gate,publish)
        self.assertLess(gate,s.index("run_smoke(",s.index("def smoke(job,")))
        self.assertIn("practice-gate.json",s[gate:publish])
if __name__=="__main__": unittest.main()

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
NAMES=["KestrelCruise","KestrelFlare","KestrelNatural","KestrelBank","KestrelWearable","KestrelMouse","MaterialWrite","MaterialRead","KestrelFlight","KestrelLowJump","QuartermasterBank","QuartermasterResume","ArtisanBasket","ArtisanResume"]
def receipt(names=NAMES,sha=JOB["sha"],statuses=None):
    return {"id":42,"sha":sha,"results":[{"name":n,"status":s,"exit":0,"token":next((x[3] for x in Q.PLANS if x[0]==n),"")} for n,s in zip(names,statuses or ["pass"]*len(names))]}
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
    def test_canonical_package_checks_before_latest_publish(self):
        from pathlib import Path
        s=Path(__file__).with_name("Package.py").read_text(encoding="utf8")
        gate=s.index("qualify_staged(job,")
        publish=s.index("write(LATEST, job)",gate)
        self.assertLess(gate,publish)
        self.assertLess(gate,s.index("run_smoke(",s.index("def smoke(job,")))
        self.assertIn("practice-gate.json",s[gate:publish])
if __name__=="__main__": unittest.main()

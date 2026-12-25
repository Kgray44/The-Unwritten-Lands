"""Strict study fixture; synthetic traces are parser tests, never native evidence."""
import csv,tempfile,unittest
from pathlib import Path
import StudioRayFogInjectionEvidence as E

class RayFog(unittest.TestCase):
    def test_profile_is_one_field(self):
        a=E.profile("RayFogOff").splitlines();b=E.profile("RayFogOn").splitlines()
        self.assertEqual([(x,y) for x,y in zip(a,b) if x!=y],[("Fog=0","Fog=1")])
        self.assertIn("Sun=1",a)
        self.assertIn("Hardware=1",a)
        self.assertIn("Lumen=1",a)
    def test_gpu_scope_and_negative_control(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"gpu.csv"
            def export(on,missing=False):
                with p.open("w",newline="") as f:
                    w=csv.writer(f);w.writerow(["ThreadId","ThreadName","TimerId","TimerName","StartTime","EndTime","Duration","Depth"])
                    for i in range(3):
                        t=i+1
                        w.writerow([1,"GPU0-Graphics0",1,"VolumetricFog",t,t+.1,.1,5])
                        if on:
                            w.writerow([1,"GPU0-Graphics0",2,"VolumetricFog::RaytraceDirLightShadow",t+.02,t+.05,.03,6])
                            if not missing or i!=1:w.writerow([1,"GPU0-Graphics0",3,"RayTracedShadowedDirectionalLight",t+.025,t+.035,.01,7])
                return E.gpu_pass_window(p,0,5)
            a=export(False);b=export(True);self.assertEqual(E.gpu_pair(a,b)["on"]["dispatch_events"],3)
            with self.assertRaises(Exception):E.gpu_pair(a,export(True,True))
            with self.assertRaises(Exception):E.gpu_pair(b,b)
    def test_marker_is_read_only_private_phase_lease(self):
        p=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp"
        s=p.read_text()
        a=s.split('if(FParse::Param(FCommandLine::Get(),TEXT("StudioRayFogInjectionWitness")))',1)[1].split("#endif",1)[0]
        self.assertNotIn("->Set",a);self.assertIn("r.RayTracing.Shadows.Supported",a)
        self.assertIn("ShaftPhase.Lease==this&&ShaftPhase.World.Get()==Owner.GetWorld()",s)
if __name__=="__main__":unittest.main()

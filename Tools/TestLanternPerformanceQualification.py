import json,subprocess,tempfile,types,unittest
from pathlib import Path
import LanternPerformanceQualification as L

class UncappedRunnerTests(unittest.TestCase):
    def setUp(self):
        base=Path(r"D:\UnwrittenLands\Evidence\LanternPerformanceTests")
        base.mkdir(parents=True,exist_ok=True)
        self.temp=tempfile.TemporaryDirectory(dir=base);self.root=Path(self.temp.name)
        self.engine=types.SimpleNamespace(ROOT=self.root,LOG=self.root/"Evidence",SLOTS=self.root/"Slots")
        for p in (self.root/"Tests",self.engine.LOG,self.engine.SLOTS):p.mkdir()
        self.job={"id":42,"sha":"1"*40}
        self.edition="twin"
        self.names=('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail')
    def tearDown(self):self.temp.cleanup()
    def site_log(self,twin):
        return "".join(f"LANTERN_SITE name={n} twin={int(twin)} xyz=1.000,2.000,3.000 camera=4.000,5.000 FOV=90.000\n" for n in self.names)
    def test_exact_source_profile_and_evidence_paths(self):
        revision=subprocess.check_output(["git","rev-parse","HEAD"],cwd=L.REPO,text=True).strip()
        profile,p_hash,f_hash=L.exact_source({"sha":revision})
        self.assertEqual(profile.SITES,self.names)
        self.assertEqual(len(p_hash),64);self.assertEqual(len(f_hash),64)
        p=L.paths(self.job,self.engine,self.edition,"1234567890")
        args,frames=L.arguments(self.job,self.engine,p,profile,self.edition)
        self.assertEqual(frames,5480)
        self.assertIn("-ExitAfterCsvProfiling",args)
        self.assertFalse(any(a.startswith(("-fps=","-Deterministic","-Benchmark")) for a in args if isinstance(a,str)))
        self.assertTrue(any("t.MaxFPS 0,r.VSync 0,csv.Benchmark 0,csv.ForceExit 0" in str(a) for a in args))
        self.assertFalse(any("Shot" in str(a) for a in args))
        self.assertTrue(p["profile"].is_relative_to(self.root/"Tests"))
        self.assertNotEqual(p,L.paths(self.job,self.engine,self.edition,"1234567890","warm"))
        with self.assertRaises(ValueError):L.paths(self.job,self.engine,self.edition,"1234567890","invalid")
        with self.assertRaises(ValueError):L.paths(self.job,self.engine,"../bad","1234567890")
    def test_exact_edition_and_station_order(self):
        self.assertEqual(len(L.site_rows(self.site_log(True),"twin",self.names)),12)
        with self.assertRaises(ValueError):L.site_rows(self.site_log(False),"twin",self.names)
        with self.assertRaises(ValueError):L.site_rows(self.site_log(True)+"LANTERN_SITE name=Spawn twin=1 xyz=1,2,3 camera=4,5 FOV=90\n","twin",self.names)
        with self.assertRaises(ValueError):L.site_rows(self.site_log(True).replace("name=Dense","name=Rock"),"twin",self.names)
    def test_matching_real_camera_and_position(self):
        a=L.site_rows(self.site_log(False),"control",self.names)
        b=L.site_rows(self.site_log(True),"twin",self.names)
        self.assertTrue(L.paired_views(a,b))
        n,p,c,f=b[2]
        for change in ((n,(p[0]+.02,p[1],p[2]),c,f),(n,p,(c[0]+.01,c[1]),f),(n,p,c,f+.1)):
            other=list(b);other[2]=change
            with self.assertRaises(ValueError):L.paired_views(a,other)
    def test_one_csv_and_no_screenshot_contamination(self):
        profile=L.paths(self.job,self.engine,"control","1234567890")["profile"]
        directory=profile/"Saved/Profiling/CSV";directory.mkdir(parents=True)
        (directory/"Native.csv").write_bytes(b"x"*200)
        evidence=L.csv_evidence(profile);self.assertEqual(len(evidence["csv_sha256"]),64)
        (directory/"Second.csv").write_bytes(b"x"*200)
        with self.assertRaises(RuntimeError):L.csv_evidence(profile)
        (directory/"Second.csv").unlink()
        image=profile/"Saved/Screenshots/Windows/Frame.png";image.parent.mkdir(parents=True);image.write_bytes(b"test")
        with self.assertRaises(RuntimeError):L.csv_evidence(profile)
    def test_pso_reporting_is_lower_bound_not_invented_zero(self):
        self.assertIsNone(L.pso_lower_bound("no counters emitted"))
        report=L.pso_lower_bound("LogPSOHitching: Encountered 100 PSO creation hitches so far (20 graphics, 80 compute). 1 of them were precached.\nLogPSOHitching: Encountered 350 PSO creation hitches so far (73 graphics, 277 compute). 0 of them were precached.")
        self.assertEqual(report["reported_hitches_at_least"],350);self.assertEqual(report["compute"],277)
    def test_unqualified_phase_cannot_produce_fps(self):
        for status in ("FAIL","YIELDED"):
            with self.assertRaises(RuntimeError):L.validate_pair([{"edition":"control","status":status},{"edition":"twin","status":"PASS"}],None)

if __name__=="__main__":unittest.main()

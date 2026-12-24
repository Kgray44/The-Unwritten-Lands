"""No native process launched by these safeguards."""
from pathlib import Path
import hashlib, tempfile, unittest, json
from LanternQualification import prepare_seed, snapshot_saves, screenshot_evidence, valid_captures
from LanternPrivate import configure_renderer
import struct

class GateTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(dir=r"D:\UnwrittenLands\Evidence\LanternPrivateTests")
        self.root=Path(self.temp.name)
        self.tests=self.root/"Tests"; self.tests.mkdir()
        self.control=self.tests/"BookRoute-LanternControl243"
        self.twin=self.tests/"BookRoute-LanternTwin243"
        save=self.control/"Saved/SaveGames/Probe_Wildwood.sav"
        save.parent.mkdir(parents=True);save.write_bytes(b"GVASdisposable")
    def tearDown(self):self.temp.cleanup()
    def test_seed_exact_and_fresh(self):
        expected=snapshot_saves(self.control)
        prepare_seed(self.root,self.twin,self.control,expected)
        self.assertEqual(snapshot_saves(self.twin),expected)
        with self.assertRaises(RuntimeError):prepare_seed(self.root,self.twin,self.control,expected)
    def test_seed_wrong_profile_and_mutation(self):
        expected=snapshot_saves(self.control)
        with self.assertRaises(RuntimeError):prepare_seed(self.root,self.tests/"Owner",self.control,expected)
        (self.control/"Saved/SaveGames/Probe_Wildwood.sav").write_bytes(b"GVASchanged")
        with self.assertRaises(RuntimeError):prepare_seed(self.root,self.twin,self.control,expected)
        self.assertFalse(self.twin.exists())
    def test_png_size(self):
        path=self.control/"Saved/Screenshots/Windows/one.png";path.parent.mkdir(parents=True)
        path.write_bytes(b"\x89PNG\r\n\x1a\n"+struct.pack(">I",13)+b"IHDR"+struct.pack(">II",1280,720))
        self.assertEqual(len(screenshot_evidence(self.control)),1)
        path.write_bytes(b"invalid")
        with self.assertRaises(RuntimeError):screenshot_evidence(self.control)
    def test_wind_captures_required(self):
        rows=[{"sha256":str(i)} for i in range(20)]
        self.assertTrue(valid_captures("Twin",rows))
        self.assertTrue(valid_captures("Control",rows[:15]))
        self.assertFalse(valid_captures("Twin",rows[:15]))
        rows[18]=rows[17]
        self.assertFalse(valid_captures("Twin",rows))
        menu=[{"sha256":str(i)} for i in range(15)]
        menu[1]=menu[0]
        self.assertFalse(valid_captures("Control",menu))
        self.assertFalse(valid_captures("Control",menu[2:]))
    def test_private_renderer_only_idempotent(self):
        p=self.root/"Config/DefaultEngine.ini";p.parent.mkdir()
        base="[/Script/Engine.RendererSettings]\nr.AllowStaticLighting=False\n[Other]\nA=1\n"
        p.write_text(base)
        project=self.root/"UnwrittenLands.uproject"
        descriptor={"Plugins":[{"Name":"DynamicWind","Enabled":True},{"Name":"ProceduralVegetationEditor","Enabled":True,"TargetAllowList":["Editor"]}]}
        project.write_text(json.dumps(descriptor))
        configure_renderer({},self.root);self.assertEqual(p.read_text(),base)
        self.assertEqual(json.loads(project.read_text()),descriptor)
        configure_renderer({"lantern_private":True},self.root);first=p.read_text()
        configure_renderer({"lantern_private":True},self.root)
        self.assertEqual(p.read_text(),first)
        actual=json.loads(project.read_text());self.assertTrue(actual["Plugins"][0]["Enabled"]);self.assertFalse(actual["Plugins"][1]["Enabled"])
        self.assertIn("r.Nanite.AllowVoxels=1",first);self.assertIn("r.Nanite.AllowAssemblies=1",first);self.assertIn("[Other]\nA=1",first)
class WindDriverScope(unittest.TestCase):
    def test_actual_mode_and_exit_restoration_required(self):
        from LanternWindQualification import trial_solver_evidence
        start="LANTERN_WIND_SOLVER trial=1 previous=1 active=0"
        end="LANTERN_WIND_SOLVER trial=0 previous=1 restored=1"
        self.assertEqual(trial_solver_evidence(start+"\n"+end),{"previous":1,"active":0,"restored":1})
        for bad in (start,end,start+"\n"+end.replace("restored=1","restored=0"),start.replace("active=0","active=1")+"\n"+end):
            with self.assertRaises(RuntimeError):trial_solver_evidence(bad)
if __name__=="__main__":unittest.main()

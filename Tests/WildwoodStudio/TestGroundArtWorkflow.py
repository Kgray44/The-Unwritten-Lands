import hashlib,json,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/WildwoodStudio"))
from GroundArtTrialTransfer import local_package,expect
from GroundArtTrialNativeAdmission import observe
class GroundArtWorkflowTest(unittest.TestCase):
    def test_path_escape_and_wrong_namespace(self):
        self.assertEqual(local_package("Content/Foundry/StudioGroundArtCC0/grass/mesh.uasset").suffix,".uasset")
        for invalid in ("Content/Foundry/StudioGroundArtCC0/../Source/a.uasset","Content/Foundry/Scans/a.uasset","D:/root/x.uasset","Content/Foundry/StudioGroundArtCC0/Foo.exe"):
            with self.assertRaises(RuntimeError):local_package(invalid)
    def test_exact_actual_log_parser(self):
        # Synthetic parser fixture only; never an actual native visual receipt.
        # No writes outside D; this fixture lives in the source test directory.
        base=ROOT/"Tests/WildwoodStudio"
        with tempfile.TemporaryDirectory(dir=base) as temporary:
            receipt=Path(temporary)/"synthetic.json"
            records=[["/Game/Test/Source"+str(i),"material",.4,.4,.4,0.,11+i,1] for i in range(13)]
            receipt.write_text(json.dumps({"records":records}),encoding="utf8")
            digest=hashlib.sha256(receipt.read_bytes()).hexdigest()
            lines=[f"STUDIO_GROUND_ART_TRIAL admitted=13 fresh_receipt_sha256={digest}"]
            roles=[(20,i) for i in range(3)]+[(21,i) for i in range(5)]+[(22,i) for i in range(5)]
            for i,(r,v) in enumerate(roles):
                lines.append(f"STUDIO_GROUND_ACCENT_SOURCE role={r} variant={v} mesh={records[i][0]} material={records[i][1]} triangles={11+i} opaque=1 rooted={int(i>=3)}")
            lines.extend(["STUDIO_GROUND_ACCENT_TILE tile=-1,0 branch=0 tuft=4 broadleaf=3 admitted=7 rejected=2 pending_visual=1",
                "STUDIO_GROUND_ACCENT_ROOTED_BATCH role=21 variant=0 count=4 heel_z=0 height=12 heel_x=0 heel_y=0 wpo=1",
                "STUDIO_GROUND_ACCENT_ROOTED_BATCH role=22 variant=0 count=3 heel_z=0 height=12 heel_x=0 heel_y=0 wpo=1"])
            raw="\n".join(lines)
            result=observe(raw,digest,receipt)
            self.assertFalse(result["release_eligible"]);self.assertEqual(result["actual_motion_contact"],"NOT_RUN")
            for bad in (raw.replace("triangles=11 ","triangles=90 "),raw.replace("admitted=7","admitted=8"),raw.replace("tuft=4","tuft=0"),raw.replace("wpo=1","wpo=0"),raw.replace(lines[1],"")):
                with self.assertRaises(RuntimeError):observe(bad,digest,receipt)
    def test_exact_driver_seam(self):
        driver=(ROOT/"Tools/StudioNative.py").read_text(encoding="utf8")
        transfer=(ROOT/"Tools/WildwoodStudio/GroundArtTrialTransfer.py").read_text(encoding="utf-8-sig")
        receipt=(ROOT/"Tools/WildwoodStudio/GroundArtTrialReceipt.py").read_text(encoding="utf8")
        for source in (driver,transfer,receipt):compile(source,"source","exec")
        self.assertLess(driver.index("profile.mkdir()"),driver.index("install_private_receipt(profile"))
        self.assertLess(driver.index("install_private_receipt(profile"),driver.index('args.append("-StudioGroundArtTrial")'))
        self.assertNotIn("approved_destination_user_dir",receipt)
        self.assertIn("approved_trial_attempt",receipt)
        self.assertIn('with P.lock("worker")',transfer)
        self.assertIn("pending.rename(dest)",transfer)
        self.assertIn("STUDIO_GROUND_ART_FULL_EDITOR_SUBSYSTEM_ADMITTED",transfer)
        self.assertIn('sections==old["lod0_sections"]',transfer)
        self.assertIn("all(after[k]==v for k,v in old.items())",transfer)
if __name__=="__main__":unittest.main()

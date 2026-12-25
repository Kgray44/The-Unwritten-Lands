import json,hashlib,tempfile,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R/"Tools"),str(R/"Tests/WildwoodStudio")]
import StudioReviewedPreview as V
class ReviewedOwner(unittest.TestCase):
 def test_private_candidate_mask_and_exact_manifest(self):
    c={"source":"1"*40,"dll":"2"*64,"dll_sha1":"3"*40,"copy":"4"*64,"assets":"5"*64,"mask":4}
    m=V.manifest(c,"fixture")
    self.assertEqual(m.splitlines(),[b"STUDIO_REVIEWED_PREVIEW_V2",b"fixture",b"1"*40,b"2"*64,b"3"*40,b"4"*64,b"5"*64,b"4",b"-",b"-",b"-"])
    for bad in (dict(c,mask=0),dict(c,mask=5),dict(c,source="0"*40)):
        with self.assertRaises(RuntimeError):V.manifest(bad,"fixture")
    with self.assertRaises(RuntimeError):V.manifest(c,"owner")
    with self.assertRaises(RuntimeError):V.manifest(c,"owner",("a"*64,"b"*64,"c"*64+":"+"a"*64))
    self.assertEqual(len(V.manifest(c,"owner",("a"*64,"b"*64,"c"*64+":"+"d"*64)).splitlines()),11)
 def test_asset_closure_rejects_extra_changed_or_duplicate(self):
    with tempfile.TemporaryDirectory(dir=R/"Tests") as d:
      root=Path(d).resolve();p=root/"Project";f=p/"Content"/"sample.uasset";f.parent.mkdir(parents=True);f.write_bytes(b"fixture")
      seal=root/"assets.json";row={"path":"Content/sample.uasset","sha256":V.sha(f),"bytes":7}
      def write(rows):seal.write_text(json.dumps({"project":str(p),"files":rows}));return V.sha(seal)
      pin=write([row]);self.assertEqual(V.native_assets(p,seal,pin),pin)
      g=f.with_suffix(".ubulk");g.write_bytes(b"unexpected")
      with self.assertRaises(RuntimeError):V.native_assets(p,seal,pin)
      g.unlink()
      bad=write([row,row])
      with self.assertRaises(RuntimeError):V.native_assets(p,seal,bad)
      pin=write([row]);f.write_bytes(b"changed")
      with self.assertRaises(RuntimeError):V.native_assets(p,seal,pin)
 def test_v2_renderer_requires_exact_typed_log(self):
    from ArtEvidence import source,LIMITS
    data='STUDIO_LOCAL_PREVIEW policy=V2 cc0=1 ground_art=0 typed_mask=4 private_journey=1\nSTUDIO_GROUND mode=private_height_blend_trial admitted=1 actual=MI_WildwoodStudioGround\n'
    data+=''.join(f'STUDIO_CC0_SOURCE role={role} variant={v} source={source(role,v)}\n' for role in range(14,20) for v in range(LIMITS[role]))
    data+='STUDIO_LOCAL_PREVIEW_RENDERER stage=ArrivalSettled rt=1 rt_enabled=1 hwgi=1 gi=1 vsm=1 rt_sun=0 volume=1 component_volume=1\nSTUDIO_CC0_PRODUCTION_TEXTURES stage=ArrivalSettled materials=6 source=22 ready=22 full_2k=1\n'
    self.assertEqual(V.inspect_runtime(data,['ArrivalSettled'],1,policy="V2")["profile"],V.PROFILE)
    for x in (data.replace("typed_mask=4","typed_mask=5"),data.replace("hwgi=1","hwgi=0"),data.replace("ready=22","ready=21"),data+"STUDIO_LOCAL_PREVIEW policy=V1"):
        with self.assertRaises(RuntimeError):V.inspect_runtime(x,['ArrivalSettled'],1,policy="V2")
    with self.assertRaises(RuntimeError):V.inspect_runtime(data,['ArrivalSettled'],1)
 def test_relocation_is_explicit_and_observations_fixture_only(self):
    native=(R/"Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text()
    self.assertIn("const bool Observation=Fixture&&Value.IsEmpty()",native)
    self.assertIn("(Geo&&GeographyWitnesses.ContainsByPredicate(Matches))",native)
    self.assertIn("(Menu&&MenuWitnesses.ContainsByPredicate(Matches))",native)
    for flag in ("StudioHydraulicWitness","StudioHydraulicCloseWitness","StudioSeatWitness","StudioGroundFootprintWitness","StudioGroundLifeWitness","StudioLightingReadback","WildwoodStudioCurtainReview","WayfinderReview"):
        self.assertIn('TEXT("'+flag+'")',native)
    for rejected in ("StudioGroundArtTrial","StudioGroundEcologyV2","StudioMossColonies","StudioSteepSlopeMaterial","StudioBermudaNearTrial","StudioGroundSSSControl","StudioGroundSSSArm="):
        self.assertNotIn('TEXT("'+rejected+'")',native)
    py=(R/"Tools/StudioReviewedPreview.py").read_text()
    for token in ("ACTUAL_EDITOR_COMPILE_REUSED_EXACT_RELOCATED_DLL","origin_compile_receipt_sha256","source_verified_before_after","original_assets_identical_to_relocated","RELOCATED_MODULES<=seen","origin_editor_exit","relocation is not an independent successful compilation","source_include_closure"):
        self.assertIn(token,py)
 def test_native_scope_flags_and_receipt_names_have_distinct_types(self):
    native=(R/"Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text(encoding="utf8")
    self.assertIn('Geo=FParse::Param(Args,TEXT("WildwoodStudioCoverage"))',native)
    self.assertIn('GeographyReceipt=Narrow(Lines[9])',native)
    self.assertIn('RouteReceipt=Narrow(Lines[8])',native)
    self.assertIn('Qualification Q{Exact,Supported,RouteReceipt,GeographyReceipt,Approval',native)
    self.assertNotIn('Geo=Narrow(',native)
 def test_exact_native_directory_normalization_and_disposable_fail_fast(self):
    import ntpath
    native=(R/"Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text(encoding="utf8")
    # UE source contract: ProjectDir is trailing-slash suffixed, IsSamePath
    # does not remove that suffix. Both operands must be directory-normalized
    # before strict identity comparison, never prefix-based admission.
    order=[native.index(t) for t in ("FString ActualProject=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());", "FString ExpectedProject=Root/TEXT(\"WildwoodStudioV2Runtime\")/Revision.Left(12)/TEXT(\"Project\");", "FPaths::NormalizeDirectoryName(ActualProject);", "FPaths::NormalizeDirectoryName(ExpectedProject);", "if(!FPaths::IsSamePath(ActualProject,ExpectedProject))return Reject(TEXT(\"project_directory\"));")]
    self.assertEqual(order,sorted(order))
    self.assertNotIn("ActualProject.StartsWith",native)
    # A Windows directory path model exercises intended equivalence only;
    # native admission still requires the actual compiled UE route.
    expected=r"D:\UnwrittenLands\WildwoodStudioV2Runtime\77eadd1b4464\Project"
    same=lambda candidate:ntpath.normcase(ntpath.normpath(candidate))==ntpath.normcase(ntpath.normpath(expected))
    self.assertTrue(same(expected+"/"));self.assertTrue(same(expected.replace("\\","/")))
    for bad in (expected+"Other",expected+"/Child",expected.replace("77eadd1b4464","31c6ad7d1a18"),expected.replace("WildwoodStudioV2Runtime","WildwoodStudioRuntime")):
      self.assertFalse(same(bad))
    self.assertIn("const bool FixtureFailFast=Fixture&&!Owner&&FApp::IsUnattended()",native)
    self.assertIn('if(FixtureFailFast)FPlatformMisc::RequestExitWithStatus(false,1);',native)
    self.assertIn('STUDIO_V2_ADMISSION REJECT reason=%s disposable_fail_fast=%d',native)
    self.assertIn('STUDIO_V2_ADMISSION PASS kind=fixture typed_mask=%u',native)
    self.assertIn('STUDIO_V2_ADMISSION PASS kind=owner typed_mask=%u',native)
    self.assertIn('if(Admitted!=Supported)return Reject(TEXT("owner_contract"));',native)
    self.assertEqual(native.count('RequestExitWithStatus('),1)
 def test_native_scope_real_mask_and_launcher_interlock(self):
    s=(R/"Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp").read_text()
    for t in ("Supported=Bit(Feature::MossColonies)","Genesis::RunningBuild::Revision","GetModuleFilename","DigestFile(ActualModule","AdmitFixture(C,R)","AdmitOwner(C,R,Q)","StudioPlayerProfileV2","WayfinderTest-Studio-V2-Coverage-","WildwoodStudioV2Runtime","SeenKeys.Contains(Lower)","WITH_EDITOR && UE_BUILD_DEVELOPMENT"):
      self.assertIn(t,s)
    self.assertNotIn('TEXT("StudioMossColonies")',s)
    q=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text()
    self.assertIn('ReviewedV2CommandMask()==WildwoodStudio::ReviewedPreview::Bit',q)
    ps=(R/"Tools/PlayStudioV2.ps1").read_text()
    body=ps[ps.index("$worker=$null;"):]
    keys=("Open-StudioPreviewWorker $Root","Assert-StudioPreviewIdle $Root","--action owner-command","New-StudioPreviewLease $Root","Start-Process -FilePath $editor","$worker.Unlock(0,1)","$game.WaitForExit()","$lease.Dispose()")
    positions=[body.index(k) for k in keys];self.assertEqual(positions,sorted(positions))
    self.assertNotIn("StudioLocalPreviewV1",ps)
    self.assertNotIn("latest.json",ps)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=R/"WildwoodStudio"
def text(n):return (W/n).read_text()
class Preview04(unittest.TestCase):
 def test_private_exact_and_no_fixture(self):
  s=text("StudioHanamiPreview02Native.cpp");a=s[s.index("bool ReadPreview04Owner()"):s.index("HanamiPreview02::Mask ReadPreview02()")]
  for k in ("FApp::IsUnattended()","IsRunningCommandlet()","HanamiPrivatePreview04Runtime","Hanami-PrivatePreview04-Owner","HANAMI_PRIVATE_PREVIEW04_REVIEWED_OWNER","DecisionSHA1","SameDLL","owner_switch_scope","no_save=1","bracken_d=0"):self.assertIn(k,a)
  self.assertNotIn("StudioHanamiPreview02Grouped",a)
  self.assertNotIn("a724ed927c96",a)
  self.assertIn('DecisionSHA1[]=TEXT("")',s)
 def test_actual_geometry_and_material(self):
  s=text("StudioWorld.cpp")
  for k in ("Owner04Physical","Spec.NaturalInletBanks=NaturalInletRequested","Digest!=0xef95cfb9u","883973368DF7A46EC57C16D1F9A4AC8F87D69941","InletContacts!=66","MeadowContacts","ApprovedOwnerAsync"):self.assertIn(k,s)
  self.assertIn("HanamiRockMossFinishArm(const TCHAR* Args){if(HanamiPreview04Owner())return 1",text("StudioHanamiSpringFloorScope.h"))
 def test_actual_upload_and_shared_victim(self):
  s=text("StudioSharedSwardNative.cpp")
  for k in ("Owner04UploadFence.IsFenceComplete()","CommitOwnerUpload","Follow::StillValid(S.Victim","Follow::Fits","S.PlanInvalid","S.Planned.IsReady()","if(!S.AttendedOwner04)","gpu_readback=0","S.RetiredFence.BeginFence()"):self.assertIn(k,s)
  self.assertIn("ResourceValidated",text("BermudaSharedSeatAtlas.h"))
 def test_live_source_and_no_fixed_ev(self):
  s=text("StudioLightingStudy.cpp")
  for k in ("Owner04Live","HanamiAttendedPreviewEnabled(&World)","Owner04SourceValid","PhotometricCacheActive.Store(!Owner04Live||HanamiPreview04Smoke())","actual_source_lux=%.6f cache_ev=%.6f live_climate=1 fixture_ev=0","STUDIO_HANAMI_PREVIEW04_LIVE_LIGHT_RELEASE"):self.assertIn(k,s)
  self.assertIn("!FApp::IsUnattended()",text("StudioHanamiPreview02Native.h").split("inline int32 HanamiPreview02PhotometricArm()",1)[1].split("inline float HanamiPreview02ReferenceEV()",1)[0])
 def test_exclusive_url_and_genuine_smoke(self):
  self.assertIn("HanamiPreview04Owner()&&World->URL.HasOption(HanamiPreview04Option)",text("StudioRoute.h"))
  self.assertIn("HanamiPreview04Owner()||WildwoodStudio::HanamiPreview04Smoke()", (R/"Keybinds.cpp").read_text(encoding="utf-8").replace("!WildwoodStudio::","WildwoodStudio::"))
  self.assertIn("Hanami - Rosewater Feedback Preview 04",(R/"UI/WayfinderMenu.cpp").read_text(encoding="utf-8"))
if __name__=="__main__":unittest.main()

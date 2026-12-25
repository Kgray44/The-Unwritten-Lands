import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def test_independent_profiles(self):
  s=(R/"StudioRoute.h").read_text(encoding="utf8")
  oak=s.split("inline bool OakCohortCommandScope()",1)[1].split("inline bool HanamiYoshinoRequested()",1)[0]
  han=s.split("inline bool HanamiYoshinoCommandScope()",1)[1].split("inline bool ProjectEnabled",1)[0]
  for scope in (oak,han):
   for flag in ("StudioVendorGrassTrial","StudioVendorGrassDenseTrial","StudioVendorGrassMeadowTrial","StudioHumidForestFloorTrial"):
    self.assertIn('TEXT("'+flag+'")',scope)
  self.assertIn('TEXT("StudioMixedForestWalk")',han);self.assertIn('TEXT("StudioOakCohort")',han)
  h=(R/"StudioHumidFloorScope.h").read_text(encoding="utf8")
  for flag in ("StudioHanamiYoshinoTrial","StudioHanamiWalk","StudioHanamiPetalGroundTrial","StudioVendorGrassMeadowTrial","StudioOakCohort"):
   self.assertIn('TEXT("'+flag+'")',h)
  self.assertIn('VendorGrassMeadow&&!VendorGrassDense',(R/"StudioBermudaTrialNative.cpp").read_text(encoding="utf8"))
 def test_known_native_compile_repairs(self):
  world=(R/"StudioWorld.cpp").read_text(encoding="utf8")
  self.assertIn("const auto HanamiWaterWitness=",world);self.assertIn('!HanamiWaterWitness(Layout.LakeCenter',world)
  self.assertNotIn("const auto Water=[&](const WildwoodStudio::Rosewater::Point",world)
  hud=(R.parent/"UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
  self.assertIn('Hanami?FString::Printf(TEXT("HanamiWalk%02dView%d"),Station,View):FString::Printf(TEXT("MixedWalk%02dView%d"),Station,View)',hud)
if __name__=="__main__":unittest.main()

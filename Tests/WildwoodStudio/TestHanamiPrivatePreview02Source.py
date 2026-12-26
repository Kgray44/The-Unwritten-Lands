import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=ROOT/"WildwoodStudio"
def read(name):return (W/name).read_text(encoding="utf-8")
class Preview02(unittest.TestCase):
 def test_profile_and_manifest(self):
  native=read("StudioHanamiPreview02Native.cpp")
  for literal in ("HanamiPrivatePreview02Runtime","Hanami-PrivatePreview02-Owner","WayfinderTest-Studio-Coverage-Biome-HanamiNative-Preview02-","WayfinderTest-Studio-Review-Preview02-","Seen.Contains(Lower)","Preview02Digest(Module","HanamiPreview02-owner-review.manifest","ReviewedRows[6]==Lines[7]"):self.assertIn(literal,native)
  self.assertNotIn('TEXT("StudioHanamiDenseLitter")',native)
  self.assertNotIn('TEXT("StudioHanamiBroadField")',native)
  self.assertNotIn('TEXT("StudioHanamiMeadowSurface")',native)
 def test_route_isolated(self):
  s=read("StudioRoute.h")
  self.assertIn("World->GetNetMode()==NM_Standalone",s)
  self.assertIn("World->URL.HasOption(HanamiPreview02Option)&&!World->URL.HasOption(HanamiAttendedOption)",s)
  self.assertIn("if(World->URL.HasOption(HanamiPreview02Option))return false",s)
  self.assertIn("if(HanamiPreview02Requested()||PveGapSurveyRequested()",s)
  self.assertIn("HanamiLocalVisitOption()", (ROOT/"UI/WayfinderMenu.cpp").read_text(encoding="utf-8"))
  review=(ROOT/"UI/WayfinderStudioReview.cpp").read_text(encoding="utf-8")
  self.assertIn('TEXT("Enter Hanami")',review)
  self.assertIn('TEXT("Leave Wildwood Studio")',review)
  self.assertIn("studio save authority leaked",review)
 def test_terrain_and_material(self):
  s=read("StudioWorld.cpp")
  self.assertLess(s.index("ReadPhysicalMeso(*ReliefSource"),s.index("BuildStudioAdaptive(Run.Field"))
  self.assertLess(s.index("BuildStudioAdaptive(Run.Field"),s.index('Soil->SetScalarParameterValue(TEXT("StudioMeadowSurfaceActive"'))
  self.assertIn("ValidateAdaptiveCollision(Run,Plan,*Surface)",s)
  self.assertIn("Section->ProcVertexBuffer[Index].UV2.Equals",s)
  native=read("StudioGroundNative.cpp")
  self.assertIn("HanamiMappedGroundMaster(Args,MappedPigmentArm)",native)
  self.assertIn("Witness.Bindings==(MeadowArm>=0?24:21)",native)
 def test_stock_and_contact_single_owner(self):
  s=read("ForestArtNative.cpp")
  self.assertIn("HanamiBroadFieldEnabled()",s)
  self.assertIn("NativeBudget(Plan.Items.size()",s)
  self.assertIn("CompleteDenseSeats=SeatWitness&&(HanamiPreview02Scope()",s)
  g=read("StudioGroundLifeNative.h")
  self.assertEqual(g.count("Dense.Begin(Palette)"),1)
  self.assertIn("Contact.DenseSettled=",g)
  d=read("StudioHanamiDenseLitterNative.h")
  self.assertIn("HanamiPreview02Has(HanamiPreview02::DenseDryLitter)",d)
  self.assertIn("SeatPerSlice=12",d)
  self.assertIn("Complete",d)
  self.assertIn("FinishPlan()",d)
 def test_control_relief_only(self):
  s=read("StudioHanamiPreview02Contract.h")
  self.assertIn("Off=0u,Control=PhysicalRelief",s)
  self.assertIn("&&r.ActualReviewed",s)
  self.assertIn("r.ForbiddenSwitch",s)
if __name__=="__main__":unittest.main()

import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=ROOT/"WildwoodStudio"
def read(p):return p.read_text(encoding="utf-8")
class Survey(unittest.TestCase):
 def test_scope_fixture_only(self):
  native=read(W/"StudioHanamiPreview02Native.cpp")
  self.assertIn('SurveyValue=bFixtureProfile&&HasValue',native)
  self.assertIn('V==TEXT("forest")||V==TEXT("field")',native)
  self.assertIn('!Coverage||!FParse::Param(Args,TEXT("StudioHanamiWalk"))',native)
  self.assertIn('TEXT("-FieldSurvey-"):TEXT("-ForestSurvey-")',native)
  h=read(W/"StudioHanamiPreview02Native.h")
  self.assertIn('!HanamiPreview02SurveyScope()&&FParse::Param',h)
  self.assertIn('!FApp::IsUnattended()',h)
 def test_source_anchor_before_stock(self):
  world=read(W/"StudioWorld.cpp")
  self.assertLess(world.index("Run.PreplanningOpenMeadow=true"),world.index("const double ArtStarted="))
  self.assertIn("HanamiPreview02Scope()||WildwoodStudio::HanamiOpenMeadowWalkScope()",world)
  self.assertIn("HanamiPreview02Scope()&&StudioRun->PreplanningOpenMeadow",world)
  self.assertIn("RouteCrowns.HanamiMeadowEcotone=false;RouteCrowns.HanamiBroadField=false",world)
  self.assertIn("HanamiPreview02FieldSurvey()||WildwoodStudio::HanamiOpenMeadowWalkScope()",world)
  self.assertIn("prior_field_m=35.268229,100.049948 prior_forest_m=6.059606,-106.426886",world)
 def test_native_qualified_opportunity(self):
  world=read(W/"StudioWorld.cpp");native=read(W/"ForestArtNative.cpp")
  self.assertIn("Item.BroadFieldRoot=Group.Field",native)
  self.assertIn("Seat.BroadFieldRoot",world)
  self.assertIn("Batch->GetInstanceTransform(Seat.StaticIndex,Pose,true)",world)
  self.assertIn("Candidate&&FieldSurvey&&SampleIndex==2&&!FieldRoots",world)
  self.assertIn("Candidate&&!FieldSurvey&&SampleIndex==0&&!DenseActual",world)
  self.assertIn("DenseActual!=DenseTile->Count",world)
  self.assertIn("physical=1 visible_claim=0",world)
  self.assertIn("STUDIO_HANAMI_PREVIEW02_BASE_STOCK",world)
  self.assertIn("if(Actual.BroadFieldRoot){++FieldCount;continue;}",world)
  self.assertIn("StockCount+FieldCount+RecoveryCount!=Tile->Instances||FieldCount!=Plan.HanamiFieldRoots||RecoveryCount!=Plan.HabitatRecoveryRoots)return RejectStock()",world)
  self.assertIn("RetireTile(Owner,*Tile);Failed.Add(Key);return false;};",world)
 def test_clock_real_owner_not_global(self):
  route=read(W/"StudioRoute.h")
  self.assertIn("Authority&&HanamiPreview02SurveyScope()&&Visiting(World)?Preview02SurveyClimateSeconds:Live",route)
  self.assertIn("Preview02SurveyClimateSeconds=90.",route)
  for file,count in (("CoastClimate.cpp",5),("WindFront.cpp",4),("Island.cpp",2)):
   self.assertGreaterEqual(read(ROOT/file).count("WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),"),count)
  ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertIn("Site->WindAt(Phase)",ui)
  self.assertIn("Site->RainAt(Eye,Phase),Site->GroundWetness(Phase)",ui)
  self.assertIn("actual_owner=1 diagnostic_only=1",ui)
 def test_canonical_actual_view_scope(self):
  light=read(W/"StudioLightingStudy.cpp");raster=read(ROOT/"Radiance/Raster.cpp")
  self.assertIn("PreviewSurvey=HanamiPreview02SurveyScope()&&PrivateReadback(World)",light)
  self.assertIn("PreviewSurvey&&(Sequential||CommandFixed||!CommandMode.IsEmpty())",light)
  self.assertIn("if(PreviewSurvey)FixedEV=HanamiPreview02ReferenceEV()",light)
  header=read(W/"StudioHanamiPreview02Native.h")
  self.assertIn("HanamiPreview02PhotometricArm()==2?PhotometricNormalizedFixedEV:-4.614979f",header)
  self.assertIn("CanonicalTransport::Matches(*PC,Family)",light)
  self.assertIn("HanamiPreview02SurveyScope()||FParse::Param",raster)
  ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertIn("CanonicalTransport::Read(GFrameCounter,Eye,Aim.Vector()",ui)
  self.assertIn("canonical eye actual optical clearance obstructed",ui)
if __name__=="__main__":unittest.main()

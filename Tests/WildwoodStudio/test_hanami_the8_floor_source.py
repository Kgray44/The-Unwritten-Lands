import pathlib,re,unittest
R=pathlib.Path(__file__).resolve().parents[2]
W=R/'Source/UnwrittenLands/WildwoodStudio'
class The8FloorSource(unittest.TestCase):
 def test_exact_role_support_counts_and_natural_scale(self):
  s=(W/'StudioHanamiThe8FloorSources.h').read_text()
  for i,n in enumerate((65,75,66,6,4,37,31,29)):
   pts=re.search(r'GThe8Support'+str(i)+r'\[\]=\{(.*?)\};',s).group(1)
   self.assertEqual(pts.count('FVector('),n)
   self.assertIn(f'GThe8Support{i},{n}',s)
  self.assertEqual(s.count('0.480000000,'),3)
 def test_actual_physical_root_and_same_owner(self):
  s=(W/'StudioWorld.cpp').read_text().split('bool AIsland::StudioHanamiThe8Placement',1)[1].split('bool AIsland::StudioCoverageSeat',1)[0]
  for x in ('PopulationSite(Run','Hit.GetComponent()==Surface','ActualSlope<.025','S->SupportCount','Gap>S->GapCm||Bury>S->BuryCm','halo_complete=1','existing_art_removed=0','StudioMacroClearView(Candidate,Target,0)'):
   self.assertIn(x,s)
 def test_fail_closed_and_no_wind_or_cohort_write(self):
  s=(W/'StudioHanamiThe8FloorNative.cpp').read_text()
  for x in ('__has_include("StudioHanamiThe8FloorPrivate.h")','UE_ARRAY_COUNT(HanamiThe8FloorPrivate::Paths)!=42','StudioHanamiPetalGroundTrial','StudioHanamiSpringFloorTrial','SetEvaluateWorldPositionOffset(false)','cohort_stock=0','SetCollisionEnabled(ECollisionEnabled::NoCollision)'):
   self.assertIn(x,s)
  u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  t=u.split('if(WildwoodStudio::HanamiThe8FloorNative::Requested())',1)[1].split('if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))',1)[0]
  for x in ('VerifyPrivateAssets','StudioCoverageResident','StudioHanamiThe8Placement','GetViewTarget()!=C','FScreenshotRequest::RequestScreenshot','cohort_stock=0','StudioHanamiThe8GrassACorrection'):
   self.assertIn(x,t)
  self.assertNotIn('ApplyLocalWindEdit',t)
  # UE 5.9 UStreamableRenderAsset::IsFullyStreamedIn() is non-const.
  self.assertIn('for(const auto& W:Textures){auto* T=W.Get();',t)
  self.assertIn('!T->IsFullyStreamedIn()',t)
  self.assertIn('StudioHanamiThe8FloorWitness',(W/'StudioRoute.h').read_text())
if __name__=='__main__':unittest.main()

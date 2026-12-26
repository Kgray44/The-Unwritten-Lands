from pathlib import Path
import unittest,ast
R=Path(__file__).resolve().parents[2]
D=R/'Source/UnwrittenLands/WildwoodStudio'
def read(n):return (D/n).read_text(encoding='utf8')
class Owner03(unittest.TestCase):
 def test_default_fail_closed(self):
  c=read('StudioHanamiPreview02Native.cpp');i=c.index('bool ReadPreview03Owner()');j=c.index('HanamiPreview02::Mask ReadPreview02()',i);a=c[i:j]
  self.assertIn('DecisionSHA1[]=TEXT("")',c)
  self.assertIn('Preview02Hex(HanamiPreview03Private::DecisionSHA1,40)',a)
  self.assertIn('Preview02Digest(Decision,65536)!=Lines[6]',a)
  self.assertIn('Owner03,GroundGuildCandidate',a)
  self.assertIn('FApp::IsUnattended()',a)
  self.assertNotIn('TEXT("StudioHanamiPreview02TerrainRaw")',a)
  self.assertNotIn('TEXT("StudioHanamiPreview02SharedSward")',a)
  self.assertFalse((D/'StudioHanamiPreview03OwnerPrivate.h').exists())
 def test_owner_route_and_live_climate(self):
  c=read('StudioRoute.h')
  self.assertIn('World->URL.HasOption(HanamiPreview03Option)',c)
  self.assertIn('if(World->URL.HasOption(HanamiPreview03Option))return false;',c)
  self.assertIn('HanamiPreview03Owner()?HanamiPreview03Option',c)
  self.assertIn('HanamiPreview02SurveyScope()&&Visiting(World)?Preview02SurveyClimateSeconds:Live',c)
  n=read('StudioWorld.cpp')
  self.assertIn('Spec.ContinuousDryValley=WildwoodStudio::HanamiPreview03Owner()',n)
  self.assertIn('const bool Found=StudioMixedWalkPlans(Preplanned)',n)
  self.assertIn('return PopulationSite(Run,X,Y);',n)
 def test_owner_grass_upload_distinct_from_fixture(self):
  c=read('StudioSharedSwardNative.cpp');i=c.index('if(S.AttendedOwner){');j=c.index('const GPURef Read=S.Readback;',i);a=c[i:j]
  for token in ('OwnerUploadFence.IsFenceComplete()','OwnerUploadLease','CommitOwnerUpload','actual_root_rays','gpu_readback=0','SetTextureParameterValue','UpdateGroups','PendingInvalid'):self.assertIn(token,a)
  for forbidden in ('SaveArrayToFile','EnqueueCopy','GPUVerified','FGPUCopy'):self.assertNotIn(forbidden,a)
  self.assertIn('Surface.LineTraceComponent',c)
  self.assertIn('S.Verified<S.Pending.Accepted.size()',c)
  self.assertIn('G::Commit(Lease,S.Pending.Generation,S.Pending.Place.Id)',c)
 def test_launcher_no_fixture_or_automated_route(self):
  s=(R/'Tools/WildwoodStudio/PlayHanamiResearchPreview03.py').read_text(encoding='utf8');ast.parse(s)
  self.assertIn('Storage.environment()',s);self.assertIn("with Worker.lock('worker'):",s)
  self.assertIn("actual_return_reentry",s);self.assertIn("actual_no_ordinary_save_mutation",s)
  self.assertNotIn("'-unattended'",s);self.assertNotIn("'-RenderOffscreen'",s)
  self.assertNotIn("'-StudioHanamiPreview02RichVisual'",s)
  self.assertIn("final_visual_accepted'] is False",s);self.assertIn('DISCONTINUOUS_GRASS_PATCHES',s)
  self.assertIn('actual_fixture_performance',s);self.assertIn('independent_visual_hold',s)
if __name__=='__main__':unittest.main()

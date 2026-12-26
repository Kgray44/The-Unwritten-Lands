import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
P=R/'Source/UnwrittenLands'
S=(P/'WildwoodStudio/StudioWorld.cpp').read_text()
N=(P/'WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
U=(P/'UI/WayfinderStudioCoverageReview.cpp').read_text()
C=(P/'UI/WayfinderStudioCurtain.cpp').read_text()
class ColdPlanSource(unittest.TestCase):
 def test_fixture_only_and_initial_real_bootstrap(self):
  self.assertIn('TEXT("StudioHanamiPreview02ColdPlanning"),TEXT("StudioHanamiPreview02ColdStartWitness")',N)
  self.assertIn('ColdCandidate&&(!ColdWitness',N)
  self.assertIn('StudioHanamiPreview02ColdStartWitness"))&&(!bFixtureProfile||Requested!=Transformation)',N)
  self.assertIn('!Seen.Contains(TEXT("wildwoodstudiocurtainreview"))',N)
  self.assertIn('!(bFixtureProfile&&Has(FixtureOnly))',N)
  i=S.index('for(int32 DY=-1;DY<=1;++DY)for(int32 DX=-1;DX<=1;++DX)',S.index('const double ArtStarted='))
  a=S.index('Run.ColdPlanning=WildwoodStudio::HanamiPreview02Scope()',i)
  self.assertLess(S.index('if(!Run.CC0Trial.Begin',i),a)
  self.assertLess(i,a)
  self.assertIn('FApp::IsUnattended()&&FParse::Param',S[a:a+180])
 def test_drain_no_fallback_no_wait_and_immutable_plan(self):
  self.assertIn('if((Run.AttendedAsyncStarted||Run.ColdPlanning)&&!Precomputed)',S)
  block=S[S.index('if(Run.AttendedAsyncStarted||Run.ColdPlanning){'):S.index('if(Run.ShrubPopulation.Active){TOptional<FIntPoint>')]
  self.assertNotIn('.Wait()',block)
  for token in ('Run.ColdPlanning?Here:AsyncPace::Predict','Job.Result.IsReady()','Prepared.Plan.X!=Job.Key.X','Cache.Num()+Running>=CacheCap||Running>=JobLimit','AsyncPace::CanopyJobLimit(Run.ColdPlanning)','MakeStudioArtPlan(*State,Key,Canopy)','BuildArt(*this,*Surface,Run,K,Canopy,&Prepared)'):
   self.assertIn(token,block)
  self.assertIn('Finish(AttendedNearJobs);Finish(AttendedCanopyJobs);',S)
  self.assertIn('~FWildwoodStudioRun(){FinishCanopyPlanning();}',S)
  self.assertIn('if(FullNear&&FullCanopy&&(!Run.ColdPlanning||FullDrained))',S)
  self.assertIn('queues_drained=1 full_halo=1 release=0',S)
 def test_actual_render_and_route_cannot_preempt_drain(self):
  self.assertGreaterEqual(S.count('if(Run.ColdPlanning)return false; // full halo AND drained cold work'),2)
  self.assertIn('StudioCurtainActive||!Site->StudioArrivalResident(ColdNear,ColdCanopy)',U)
  self.assertIn('StudioCurtainResidentFrame+180&&StudioCurtainReadyStreak>=2',C)
  self.assertIn('if(!Surroundings||!StudioCurtainTexturesReady)',C)
  self.assertIn('constexpr int32 NearRadius=4,CanopyRadius=14',S)
if __name__=='__main__':unittest.main()

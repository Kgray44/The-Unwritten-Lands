import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
S=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text(encoding='utf8')
H=(R/'Source/UnwrittenLands/WildwoodStudio/StudioAttendedAsyncStream.h').read_text(encoding='utf8')
class AttendedAsyncSource(unittest.TestCase):
 def test_attended_only_after_real_arrival(self):
  self.assertIn('Run.StableStreamPacing&&(WildwoodStudio::HanamiAttendedPreviewEnabled(GetWorld())||Run.AttendedAsyncDiagnostic)',S)
  route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text(encoding='utf8')
  self.assertIn('StudioHanamiAsyncStreamPacing=',route)
  self.assertIn('!FParse::Param(Args,TEXT("StudioHanamiStableStreamPacing"))||!HanamiYoshinoCommandScope()',route)
  self.assertIn('FullNear=Complete(false,NearRadius),FullCanopy=Complete(true,CanopyRadius)',S)
  self.assertIn('if(FullNear&&FullCanopy&&(!Run.ColdPlanning||FullDrained))',S)
  self.assertIn('if((Run.AttendedAsyncStarted||Run.ColdPlanning)&&!Precomputed)',S)
  self.assertIn('Prepared->Canopy==Canopy',S)
 def test_no_live_wait_and_exact_pure_recipe(self):
  b=S[S.index('if(Run.AttendedAsyncStarted||Run.ColdPlanning){'):S.index('if(Run.ShrubPopulation.Active){TOptional<FIntPoint>')]
  self.assertNotIn('.Wait()',b);self.assertIn('IsReady()',b)
  self.assertIn('MakeStudioArtPlan(*State,Key,Canopy)',b)
  self.assertIn('BuildArt(*this,*Surface,Run,K,Canopy,&Prepared)',b)
  self.assertIn('if(Trim(Run.NearTiles,NearRadius+2)||Trim(Run.CanopyTiles,CanopyRadius+2))return;',b)
  self.assertIn('Consume(true,CanopyRadius);',b)
  self.assertIn('Run.AttendedNearCache,NearRadius,AsyncPace::NearSafe',b)
  self.assertIn('Run.AttendedCanopyCache,CanopyRadius,AsyncPace::CanopySafe',b)
  self.assertIn('if(Cache.Num()+Running>=CacheCap||Running>=JobLimit)break;',b)
  self.assertIn('Finish(AttendedNearJobs);Finish(AttendedCanopyJobs);',S)
 def test_bounded_and_actual_evidence(self):
  self.assertIn('NearJobs=2,CanopyJobs=1,ColdCanopyJobs=2,NearCache=36,CanopyCache=64',H)
  self.assertIn('near_missing2=%d near_missing3=%d near_missing4=%d',S)
  self.assertIn('game_plan_fallback=0',S);self.assertIn('registered=%d',S)
if __name__=='__main__':unittest.main()

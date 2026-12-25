from pathlib import Path
import unittest
from CanopyStreamEvidence import inspect,compare_identity
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class CanopyPrefetch(unittest.TestCase):
 def test_guard_and_exact_async_only_reading_plan(self):
  s=(ROOT/'StudioWorld.cpp').read_text();f=s.split('WildwoodStudio::ForestArt::TilePlan MakeStudioArtPlan',1)[1].split('bool BuildArt',1)[0]
  self.assertIn('const FWildwoodStudioRun& Run',f);self.assertIn('PlanTile(Run.PopulationSeed,Key.X,Key.Y,Sample,Clear,&Run.Crowns,!Canopy,true,Canopy,Run.Biome.Active())',f)
  for x in ('RegisterComponent','Owner.','LineTrace','GetWorld()','Run.NearTiles','Run.CanopyTiles'):self.assertNotIn(x,f.split('// UObject, component registration, physics trace, RNG or residency access.')[-1])
  for x in ('Run.PendingCanopy.IsReady()','Run.PendingCanopyKey==Key','RadiusFromFocus(Key)>8','Run.PendingCanopy.Consume()','BuildArt(*this,*Surface,Run,Key,Canopy)','!FindNearest(false,NearRadius).IsSet()','Async(EAsyncExecution::ThreadPool','PendingCanopy.Wait();PendingCanopy.Reset()','~FWildwoodStudioRun(){FinishCanopyPlanning();}','StudioRun->FinishCanopyPlanning();'):
   self.assertIn(x,s)
  self.assertNotIn('PendingCanopy.Wait();',s.split('void AIsland::AdvanceStudio',1)[1].split('void AIsland::EndStudio',1)[0])
  self.assertIn('if(Trim(Run.NearTiles,NearRadius+2)||Trim(Run.CanopyTiles,CanopyRadius+2))return;',s)
  gate=(ROOT/'StudioRoute.h').read_text();self.assertIn('TEXT("StudioCanopyStreamWitness"),TEXT("StudioCanopyPlanPrefetch")',gate)
 def sample(self,trial,identity='abc'):
  x=int(trial)
  return ('STUDIO_STREAM_CONSUME frame=20 tile=8,9 queue_ms=22 pure_ms=3\n' if trial else '')+f'''STUDIO_STREAM_PLAN frame=20 tile=8,9 canopy=1 async={x} pure_ms=3 game_plan_ms={0 if trial else 3}
STUDIO_ART_TILE tile=8,9 instances=7 tree_collision=4 physical_scans=0 pose=ff ids={identity}
STUDIO_STREAM_REGISTER frame=20 tile=8,9 canopy=1 ms=9 total_game_ms={9 if trial else 12}
STUDIO_STREAM_SLICE frame=20 prefetch={x} focus=0,0 action=2 near=81 canopy=640 missing_near4=0 missing_canopy8=0 missing_canopy14=12 issued={x} consumed={x} discarded=0 fallback=0 queue=0 ms=12
'''
 def test_actual_registered_identity_and_partial_measurement(self):
  w={'Walk':(19,21)};a=inspect(self.sample(False),False,w);b=inspect(self.sample(True),True,w)
  self.assertEqual(compare_identity(a,b)['common_actual_registered_tiles'],1);self.assertEqual(b['phases']['Walk']['game_plan_ms']['p50'],0)
  with self.assertRaises(ValueError):compare_identity(a,inspect(self.sample(True,'new'),True,w))
  with self.assertRaises(ValueError):inspect(self.sample(True).replace('STUDIO_ART_TILE','IGNORED'),True,w)
if __name__=='__main__':unittest.main()

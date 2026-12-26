"""Static parity and ownership gates for the follow-only pure async sward plan."""
import re
from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=root/'Source/UnwrittenLands/WildwoodStudio'
if not src.exists():src=Path(__file__).parent
s=(src/'StudioSharedSwardNative.cpp').read_text(encoding='utf-8')
world=(src/'StudioWorld.cpp').read_text(encoding='utf-8')
worker=s.split('S.Planned=Async(EAsyncExecution::ThreadPool,',1)[1].split('STUDIO_SHARED_SWARD_ASYNC issue',1)[0]
sync=s.split('unsigned NoStock=',1)[1].split('const auto& P=Selected.front()',1)[0]
for name in ('Light','Patch','Lane','BladeClear','RootClear'):
 def line(text, token):
  return next(x.strip() for x in text.splitlines() if 'const auto '+token+'=' in x)
 assert line(sync,name)==re.sub(r'\bJob(Light|Patch|Forward|Lane|Clear|BladeClear|RootClear)\b',r'\1',line(worker,'Job'+name)),name
assert 'G::Clearance Clear(Plants,Metrics);' in sync
assert 'G::Clearance JobClear(Plants,Metrics);' in worker
assert 'Result.Seat=G::Build(*Source,P,Free,PlanGeneration,true,Sample,JobLight,JobPatch,JobBladeClear,JobRootClear,Roots);' in worker
assert 'S.Pending=G::Build(S.Source[P.Variant],P,Free,++S.Generation,true,Sample,Light,Patch,BladeClear,RootClear,Across);' in s
assert 'for(const auto& Root:ResidentRoots)' in worker
assert 'Roots.Clears(Pair)' in worker and 'Roots.Add(Pair)' in worker
assert not any(x in worker for x in ('LineTrace','UObject','HISM','Surface.', 'S.Cells', 'UpdateGroups','GetWorld','G::Commit','PendingTexture'))
assert 'if(S.FollowPlayer){' in s.split('const auto& P=Selected.front()',1)[1].split('S.Planned=Async',1)[0]
poll=s.split('    if(S.Planned.IsValid()){',1)[1].split('    if(S.Pending.Valid){',1)[0]
assert 'if(!S.Planned.IsReady())return;' in poll
assert '.Wait()' not in poll
assert poll.index('if(S.PlanInvalid)')<poll.index('S.Pending=MoveTemp(Result.Seat)')
assert 'CurrentFocus!=S.PlanFocus||CurrentBroad!=S.PlanBroad' in poll
assert 'Follow::StillValid(S.PlanVictim,S.Cells,S.PlanPlace' in poll
assert 'if(Planned.IsValid())PlanInvalid=true' in s
assert 'if(S.Planned.IsValid())S.PlanInvalid=true' in s
assert 'S.Tried.erase(S.PlanPlace.Id)' in poll
assert 'if(!State)return;State->DrainPlan();State->ClearGroups(Owner)' in s
assert '~FState(){DrainPlan();}' in s
assert 'const auto Sample=[State=&Run](double X,double Y){return PopulationSite(*State,X,Y);};\n        Run.SharedSward.Advance' in world
assert 'G::VerifyRow' in s and 'LineTraceComponent' in s and 'G::Commit' in s
assert 'max_jobs=1 native_rays_unchanged=1' in s
print('PASS async follow-only scheduling, byte-identical pure habitat callbacks, same G::Build, stale discard, teardown drain and unchanged native root/atlas gates; no native/performance claim')

import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=R/"WildwoodStudio"
def read(p):return p.read_text(encoding="utf8")
class AsyncRoute(unittest.TestCase):
 def test_fixture_only(self):
  s=read(W/"StudioHanamiPreview02Native.cpp")
  self.assertIn("async_route_fixture_only",s)
  self.assertIn('Requested==Transformation&&GroupMode==TEXT("transformation")',s)
  self.assertIn('Requested==TransformationControl&&GroupMode==TEXT("transformation-control")',s)
  self.assertIn('HasLandscape&&Requested==GroundGuildCandidate&&GroupMode==TEXT("ground-guild")',s)
  self.assertIn("||HasTriage||",s)
  self.assertIn("-AsyncRoute-",s)
 def test_worker_lifetime(self):
  s=read(W/"StudioWorld.cpp")
  self.assertIn("PendingLongRoute=Async(EAsyncExecution::ThreadPool,[State,LandscapeMemo]()",s)
  self.assertIn("LongRouteCancel.store(true,std::memory_order_relaxed)",s)
  self.assertIn("PendingLongRoute.Wait();PendingLongRoute.Reset();",s)
  self.assertIn("if(!RouteOwner.PendingLongRoute.IsValid()||!RouteOwner.PendingLongRoute.IsReady())return false;",s)
  self.assertIn("!OpenMeadow&&WildwoodStudio::HanamiPreview02Scope()",s)
  ui=read(R/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertIn("if(Deadline<=0.)Deadline=Now+120.",ui)
  self.assertIn("WildwoodStudio::StudioCancelMixedWalkPlans(*Site);Stop();",ui)
  self.assertIn("CompletedRouteTiles%64u==0u",s)
  self.assertIn("if(LandscapeMemo)RouteMemo.emplace()",s)
  self.assertIn("RouteMemo?RouteMemo->Read(X,Y,SourceSample):SourceSample(X,Y)",s)
  m=read(W/"StudioRouteSampleMemo.h")
  self.assertIn("std::bit_cast<std::uint64_t>(X)",m)
  self.assertIn("E.Valid&&E.X==XB&&E.Y==YB",m)
  self.assertIn("Power<=18",m)
  self.assertIn("STUDIO_MIXED_WALK_ASYNC_PROGRESS",s)
  self.assertIn("int32(Cancel())",s)
  self.assertIn("HanamiPreview02LandscapeArm()!=WildwoodStudio::HanamiPreview02::LandscapeArm::Off",ui)
  self.assertIn("Deadline=Now+360.",ui)
  self.assertIn("STUDIO_MIXED_WALK_ASYNC_BUDGET seconds=360 absolute=1 precommit_only=1 fallback=0 release=0",ui)
  self.assertLess(ui.index("if(Deadline>0.&&Now>Deadline)"),ui.index("Deadline=Now+360."))
  self.assertLess(ui.index("if(Deadline<=0.){"),ui.index("Deadline=Now+360."))
  self.assertIn("SetStage(1,120.)",ui)
 def test_unchanged_physical_owner(self):
  p=read(W/"StudioMixedRoutePhysicalPlan.h")
  for v in ("A::Safe(h,.32,1.2)",">.35","{-.65,.65}","HeelRadiusM=.75","dx*dx+dy*dy<=225.","A::PhysicalConflict(probe,art)","MW::Plan(Habitat,Edge,OakNear"):
   self.assertIn(v,p)
  s=read(W/"ForestArt.h")
  self.assertLess(s.index("plan.SlopePocketAccepted=unsigned(acceptedSlope.size())"),s.index("if(physicalRouteOnly&&metrics"))
  self.assertLess(s.index("if(physicalRouteOnly&&metrics"),s.index("if(denseGround&&ecology&&metrics&&metrics->GroundArtTrial&&!farOnly)",s.index("if(physicalRouteOnly&&metrics")))
  self.assertIn("!metrics->GroundArtTrial&&!metrics->GroundArtVariations",s)
if __name__=="__main__":unittest.main()

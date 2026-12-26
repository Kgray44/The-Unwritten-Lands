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
  self.assertIn("PendingLongRoute=Async(EAsyncExecution::ThreadPool,[State]()",s)
  self.assertIn("LongRouteCancel.store(true,std::memory_order_relaxed)",s)
  self.assertIn("PendingLongRoute.Wait();PendingLongRoute.Reset();",s)
  self.assertIn("if(!RouteOwner.PendingLongRoute.IsValid()||!RouteOwner.PendingLongRoute.IsReady())return false;",s)
  self.assertIn("!OpenMeadow&&WildwoodStudio::HanamiPreview02Scope()",s)
  ui=read(R/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertIn("if(Deadline<=0.)Deadline=Now+120.",ui)
  self.assertIn("WildwoodStudio::StudioCancelMixedWalkPlans(*Site);Stop();",ui)
 def test_unchanged_physical_owner(self):
  p=read(W/"StudioMixedRoutePhysicalPlan.h")
  for v in ("A::Safe(h,.32,1.2)",">.35","{-.65,.65}","HeelRadiusM=.75","dx*dx+dy*dy<=225.","A::PhysicalConflict(probe,art)","MW::Plan(Habitat,Edge,OakNear"):
   self.assertIn(v,p)
  s=read(W/"ForestArt.h")
  self.assertLess(s.index("plan.SlopePocketAccepted=unsigned(acceptedSlope.size())"),s.index("if(physicalRouteOnly&&metrics"))
  self.assertLess(s.index("if(physicalRouteOnly&&metrics"),s.index("if(denseGround&&ecology&&metrics&&metrics->GroundArtTrial&&!farOnly)",s.index("if(physicalRouteOnly&&metrics")))
  self.assertIn("!metrics->GroundArtTrial&&!metrics->GroundArtVariations",s)
if __name__=="__main__":unittest.main()

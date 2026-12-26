import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=ROOT/"WildwoodStudio"
def read(p): return p.read_text(encoding="utf8")
class DiagnosticDependency(unittest.TestCase):
    def test_universal_uht_header_has_no_fixture_controls(self):
        h=read(ROOT/"Horizon.h")
        self.assertIn("Horizon.generated.h",h)
        for token in ("StudioMixedWalkPlansPending","StudioCancelMixedWalkPlans","StudioMixedWalkDiagnostics.h"):
            self.assertNotIn(token,h)
        self.assertIn("bool StudioMixedWalkPlans(TArray<FStudioMixedWalkRoute>& Out) const;",h)
    def test_small_declaration_header_only(self):
        h=read(W/"StudioMixedWalkDiagnostics.h")
        self.assertIn("class AIsland;",h)
        self.assertIn("const AIsland& Owner",h)
        self.assertNotIn("#include",h)
        self.assertNotIn("GENERATED_BODY",h)
        self.assertNotIn("UFUNCTION",h)
        for source in ("StudioWorld.cpp",):
            self.assertIn('#include "StudioMixedWalkDiagnostics.h"',read(W/source))
        ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
        self.assertIn('#include "../WildwoodStudio/StudioMixedWalkDiagnostics.h"',ui)
    def test_exact_existing_lifecycle(self):
        s=read(W/"StudioWorld.cpp")
        self.assertIn("Run&&Run->LongRouteStarted&&!Run->LongRouteFinished&&Run->PendingLongRoute.IsValid()",s)
        self.assertIn("if(StudioMixedWalkPlansPending(Owner))Owner.StudioRun->LongRouteCancel.store(true,std::memory_order_relaxed);",s)
        self.assertIn("PendingLongRoute.Wait();PendingLongRoute.Reset();",s)
        ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
        self.assertIn("WildwoodStudio::StudioCancelMixedWalkPlans(*Site);Stop();",ui)
        self.assertEqual(ui.count("WildwoodStudio::StudioMixedWalkPlansPending(*Site)"),2)
        self.assertIn("if(Deadline<=0.)Deadline=Now+120.",ui)
if __name__=="__main__":unittest.main()

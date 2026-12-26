import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=ROOT/"WildwoodStudio"
def read(p):return p.read_text(encoding="utf-8")
class Grouped(unittest.TestCase):
 def test_fixture_only(self):
  n=read(W/"StudioHanamiPreview02Native.cpp")
  self.assertIn('GroupValue=bFixtureProfile&&HasValue',n)
  self.assertIn('!Coverage||FParse::Param(Args,TEXT("StudioHanamiWalk"))',n)
  self.assertIn('!FParse::Param(Args,TEXT("StudioHydraulicCloseWitness"))',n)
  self.assertIn('GroupMode==TEXT("control")&&Requested==Control',n)
  self.assertIn('GroupMode==TEXT("composed")&&Requested==Composed',n)
  self.assertIn('!IsInGameThread()||!Preview02HasGroup()',n)
  self.assertIn('compare_exchange_strong',n)
 def test_one_real_route_implementation(self):
  ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertEqual(ui.count('static FORCENOINLINE bool StudioMixedHanamiWalkStep('),1)
  self.assertIn('static FWalkState WalkStates[4]',ui)
  for arg in ('DryCorridor,1)','DryCorridor,2)','DryCorridor,3)'):self.assertIn(arg,ui)
  self.assertIn('grouped long phase handoff refused',ui)
  self.assertIn('grouped survey phase handoff refused',ui)
  self.assertIn('RestoreCanonical();RestoreBuffer();Release();MoveLease(false)',ui)
  self.assertIn('STUDIO_HANAMI_PREVIEW02_GROUP_PASS',ui)
 def test_no_skip_actual_geography(self):
  ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
  i=ui.index('STUDIO_HYDRAULIC_CONTACT_END scene=PondOutlet')
  j=ui.index('grouped eight-region handoff refused')
  self.assertLess(i,j)
  self.assertIn('Movement->bWantsToCrouch||!Grounded()||PC->GetViewTarget()!=Walker',ui)
  self.assertIn('StageDeadline=0.;return true;',ui)
 def test_capture_and_actual_dynamic_phase(self):
  ui=read(ROOT/"UI/WayfinderStudioCoverageReview.cpp")
  self.assertIn('TEXT("Preview02Forest"):TEXT("Preview02Field")',ui)
  self.assertIn('fresh survey capture folder refused',ui)
  self.assertIn('STUDIO_MIXED_WALK_IMAGE',ui)
  h=read(W/"StudioHanamiPreview02Native.h")
  self.assertIn('GroupStage==HanamiPreview02::GroupPhase::Forest?EPreview02Survey::Forest',h)
  self.assertIn('GroupStage==HanamiPreview02::GroupPhase::Field?EPreview02Survey::Field',h)
  self.assertIn('GroupStage==HanamiPreview02::GroupPhase::Long',h)
if __name__=="__main__":unittest.main()

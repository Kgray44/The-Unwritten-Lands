import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class TestShrub03OpticalSource(unittest.TestCase):
 def test_fail_closed(self):
  s=(R/'WildwoodStudio/StudioShrubOpticalNative.cpp').read_text()
  self.assertIn('StudioShrubOpticalPrivate.h',s)
  # UE5.9 returns TObjectPtr<UStaticMesh>, not a raw pointer.
  self.assertIn('const UStaticMesh* M=C.GetStaticMesh().Get();',s)
  self.assertNotIn('const auto* M=C.GetStaticMesh();',s)
  for k in ('NoCollision','SetGenerateOverlapEvents(false)','SetCanEverAffectNavigation(false)','SetSimulatePhysics(false)','ActualRoot','ReceiptSHA1','GetCustomPrimitiveData','Match('):self.assertIn(k,s)
  self.assertIn('StudioShrub03OpticalWitness',(R/'WildwoodStudio/StudioRoute.h').read_text())
  self.assertIn('CompleteShrubSeats',(R/'WildwoodStudio/ForestArtNative.cpp').read_text())
 def test_true_witness(self):
  s=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  a=s[s.index('if(FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))'):s.index('if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness")))',s.index('if(FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))'))]
  for k in ('StudioShrubRootSeat','GetNumResidentMips','ApplyLocalWindEdit','StudioMacroLighting','STUDIO_SHRUB_OPTICAL_FRAME_COMMITTED','GFrameCounter<=SRequestFrame','ActualBytes!=SPendingBytes','optical_motion=0','ReleaseShrub','ProjectWorldLocationToScreen'):self.assertIn(k,a)
  self.assertIn('const TCHAR* ShrubPhaseNames[]',a)
  self.assertNotIn('const TCHAR* Names[]',a)
  w=(R/'WildwoodStudio/StudioWorld.cpp').read_text()
  for k in ('StudioShrubRootSeat','Hit.GetComponent()!=Surface','SeatedItems','ActualRoot','SpawnM','ShrubHabitat','STUDIO_SHRUB_ANCHOR','STUDIO_SHRUB_ROOT_REJECT','halo_incomplete','visual_static_overlap','physical_overlap'):self.assertIn(k,w)
  self.assertIn('ShrubAnchor&&Kind==1',w)
  self.assertIn('if(ShrubAnchor){if(!ShrubHabitat(Q))continue;',w)
  self.assertIn('AvoidShrubAnchors.Add(AnchorM)',a)
  self.assertIn('STUDIO_SHRUB_ANCHOR_EXHAUSTED',a)
  for k in ('STUDIO_SHRUB_SEAT_GATE','STUDIO_SHRUB_BEARING_REJECT','STUDIO_SHRUB_FRAMING_REJECT','CurrentFloor.IsWalkableFloor()','bWantsToCrouch','SeatDeadline','BearingAttempt','StudioCoverageResident(ActualSeatM','Stage=7','FVector2D::Distance(High[0],High[1])>=20.','FVector2D::Distance(Low,High[0])>=64.'):self.assertIn(k,a)
  self.assertNotIn('CrouchRequested=ExplorerCrouch::Lowered(Walker)',a)
 def test_empty_or_failed_raster_rejected(self):
  from Shrub03OpticalEvidence import inspect
  for raw in ('','STUDIO_SHRUB_OPTICAL_FAIL variant=0','STUDIO_SHRUB_OPTICAL_CAPTURE PASS variant=0'):
   with self.assertRaises(ValueError):inspect(raw,Path('.'),0)
if __name__=='__main__':unittest.main()

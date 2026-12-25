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
 def test_shadow_independent_scope_and_variant_admission(self):
  s=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text();a=s[s.index('    if(FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))'):s.index('    if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness")))')]
  for k in ('StudioShrubMotionBuffer','StudioShrubStemBearing','OppositeBearing?8:0','BufferHeld()','VMI_VisualizeBuffer','GetCurrentBufferVisualizationMode','STUDIO_SHRUB_OPTICAL_CAMERA','RestoreBuffer()','RestoredTarget->GetString()!=PriorBuffer'):self.assertIn(k,a)
  scope=(R/'WildwoodStudio/StudioShrubOpticalNative.cpp').read_text()
  self.assertIn('ShrubBuffer!=TEXT("BaseColor")',scope);self.assertIn('StemBearing!=TEXT("opposite")',scope)
  route=(R/'WildwoodStudio/StudioRoute.h').read_text();self.assertIn('StudioShrubMotionBuffer',route);self.assertIn('StudioShrubStemBearing',route)
  admission=(R/'WildwoodStudio/Shrub03Accent.h').read_text()
  for k in ('ReviewedVariant==V','NativeReceiptSHA256','OpticalReviewSHA256','VisibleLowerStemStationary','IndependentLeavesRepeat','if(!A.Ready(variant)){++stats.VariantRejected;continue;}'):self.assertIn(k,admission)
  from Shrub03OpticalEvidence import matched_view
  self.assertFalse(matched_view({},{}))
  base=dict(variant=0,buffer='Lit',light='fixed',target=dict(mesh='m',material='p',cpd='c',root_m='1,2',seat_m='2,3',root_px='10,10',stem_px='10,20',upper0_px='20,20',upper1_px='30,20'),camera=dict(opposite='0',eye_cm='1,2,3',pawn_cm='1,2,3',aim='4,5,0',fov='65'))
  import copy
  b=copy.deepcopy(base);b['buffer']='BaseColor';self.assertTrue(matched_view(base,b))
  b['camera']['opposite']='1';self.assertFalse(matched_view(base,b))
  b['camera']['opposite']='0';b['target']['seat_m']='2,3.2';self.assertFalse(matched_view(base,b))
 def test_independent_precision_scope(self):
  s=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text();a=s[s.index('    if(FParse::Param(Args,TEXT("StudioShrub03OpticalWitness")))'):s.index('    if(FParse::Param(Args,TEXT("StudioBermudaOpticalWitness")))')]
  for k in ('StudioShrubPrecisionFov','TargetFov','PrecisionAimAttempts<4','STUDIO_SHRUB_PRECISION_AIM','STUDIO_SHRUB_PRECISION_VIEW','STUDIO_SHRUB_PRECISION_FRAME','FVector2D::Distance(RootPx,Low)>=12.','FVector2D::Distance(Low,High[0])>=90.','FVector2D::Distance(High[0],High[1])>=28.','Options.FieldOfView=ReturnFov','FVector2D(4.,0.)','RootDistance>=.8&&RootDistance<=1.5'):
   self.assertIn(k,a)
  self.assertIn('Precision?(PrecisionFov==TEXT("45")?45:50):65',a)
  for path in ('StudioRoute.h','StudioBermudaTrialNative.cpp','StudioGroundNative.cpp','StudioSSSTrial.h','StudioShrubOpticalNative.cpp'):
   native=(R/'WildwoodStudio'/path).read_text()
   self.assertIn('TEXT("StudioShrubPrecisionFov")',native)
   self.assertIn('TEXT("StudioShrubPrecisionFov=")',native)
  from Shrub03OpticalEvidence import inspect,matched_view
  for fov in (44,46,51,64,66):
   with self.assertRaises(ValueError):inspect('',Path('.'),1,'BaseColor',True,fov)
  for variant,buffer,opposite in ((0,'BaseColor',True),(1,'Lit',True),(2,'BaseColor',False)):
   with self.assertRaises(ValueError):inspect('',Path('.'),variant,buffer,opposite,45)
  # Actual 65-degree source defaults are unchanged; precision is never silently admitted.
  self.assertIn("expected_fov=65",(Path(__file__).parent/'Shrub03OpticalEvidence.py').read_text())
 def test_empty_or_failed_raster_rejected(self):
  from Shrub03OpticalEvidence import inspect
  for raw in ('','STUDIO_SHRUB_OPTICAL_FAIL variant=0','STUDIO_SHRUB_OPTICAL_CAPTURE PASS variant=0'):
   with self.assertRaises(ValueError):inspect(raw,Path('.'),0)
if __name__=='__main__':unittest.main()

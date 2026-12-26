from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands'
class CrownAir(unittest.TestCase):
 def test_world_root_budget(self):
  s=(R/'WildwoodStudio/HanamiDetachedPetalStudy.h').read_text();n=(R/'WildwoodStudio/StudioHanamiDetachedPetalsNative.cpp').read_text()
  for x in ('RootRangeM<=12.','RootRangeM>=18.','Base/2','2*R[I].Base','O.Assigned'):self.assertIn(x,s)
  for x in ('Allocation.Assigned!=Allocation.Original','HanamiBCScope()','I.PhysicalCollider->IsQueryCollisionEnabled()','SK_Yoshino_Cherry_01_B','SK_Yoshino_Cherry_01_C','IndividualPetalScale','Owner.SampleAtmosphere(World,Here)','camera_emitter=0'):self.assertIn(x,n)
  self.assertIn('S.Crowns.Add({I.Id,Actual,Bounds,Distance,I.Variant})',n)
 def test_actual_raster_separate(self):
  n=(R/'WildwoodStudio/StudioHanamiDetachedPetalsNative.cpp').read_text();r=(R/'Radiance/Raster.cpp').read_text();g=(R/'Radiance/HanamiCrownAirRasterRender.h').read_text()
  self.assertIn('if(RasterRequested())Group->SetRenderCustomDepth(true)',n);self.assertIn('Groups==P::Variants',n);self.assertIn('r.CustomDepthTemporalAAJitter',n)
  for x in ('CrownAirRequests<24','CrownAirLastRequest+240','HanamiCrownAirRasterExclusive','CrownAirRasterQueue.Observe'):self.assertIn(x,r)
  for x in ('CustomDepthTexture','SceneDepthTexture','AddEnqueueCopyPass','FMath::Abs(C-M)<=.5f','primary_visible_pixels','resolved_lit_claim=0'):self.assertIn(x,g)
if __name__=='__main__':unittest.main()

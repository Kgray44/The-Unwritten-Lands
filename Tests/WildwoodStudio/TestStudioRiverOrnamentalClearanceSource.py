from pathlib import Path
import unittest
class ShoreOrnamental(unittest.TestCase):
 def test_exact_source_guards(self):
  root=Path(__file__).resolve().parents[2]
  native=(root/'Source/UnwrittenLands/WildwoodStudio/StudioRiverDryNative.cpp').read_text()
  policy=(root/'Source/UnwrittenLands/WildwoodStudio/StudioRiverOrnamentalClearance.h').read_text()
  for x in ('ShoreArt&&ShoreOrnamentalPlan(P)','ShoreArt&&P.OpenSheet','Found->Variant!=Item.Variant','!Item.PhysicalCollider.IsValid()','GetCollisionEnabled()==ECollisionEnabled::NoCollision','!Static->CanEverAffectNavigation()','GroundContactRooted','!Ground.Wet&&!Ground.Channel','Hit.GetComponent()==&Surface','FMath::Abs(Heel.Z-Hit.ImpactPoint.Z+Item.EmbedCm)<=1.5','ShoreOrnamentalCrestFits(Limit,PlanCrestM)','ShoreOrnamentalCrestFits(Interleave.CrestLimitM,MaxCrest)','Endpoints!=Points.size()*2','STUDIO_HANAMI_SHORE_ORNAMENTAL_ROOTS'):
   self.assertIn(x,native)
  for x in ('Role::Grass','Role::Flower','Role::GroundTuft','Role::GroundCelandine','Role::Fern','P.Interaction==Contact::Rooted','P.HalfLengthM==0.','HeightAboveGroundM>.65','std::min(.05,.25*HeightAboveGroundM)'):
   self.assertIn(x,policy)
  self.assertNotIn('Role::Shrub',policy)
  self.assertNotIn('Role::Root',policy)
if __name__=='__main__':unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class T(unittest.TestCase):
 def test_cdom_only_submerged_camera(self):
  w=(R/'WildwoodStudio/StudioWorld.cpp').read_text();u=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  self.assertIn('if(FreshwaterSpectral::Valid(WaterClearFilm::FreshwaterArm()))',w)
  self.assertIn('C.Submerged=true;C.Seat=World(Deep.Seat)',w)
  self.assertIn('C.Eye=C.Surface-FVector(0.,0.,60.)',w)
  self.assertIn('Q.Water-Q.Ground<2.',w)
  self.assertIn('ViewIndex>(Freshwater?3:2)||C.Submerged!=(ViewIndex==3)',w)
  self.assertIn('RequiredSightViews=WildwoodStudio::FreshwaterSpectral::Valid(WildwoodStudio::WaterClearFilm::FreshwaterArm())?4:3',u)
  self.assertIn('V.Submerged?V.Bed:V.Surface',u)
  self.assertIn('StudioCoverageSeat(FVector2D(V.Source.Seat.X,V.Source.Seat.Y),Walker,Seat)',u)
 def test_actual_native_submerged_geometry_not_transport_claim(self):
  w=(R/'WildwoodStudio/StudioWorld.cpp').read_text();u=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  self.assertIn('Owner.StudioGround(C.Eye,EyeGround,&EyeWet,nullptr)',w)
  self.assertIn('EyeWet.SurfaceZ-C.Surface.Z',w)
  self.assertIn('Ground->LineTraceComponent(BedHit,C.Eye,C.Bed+Direction*3.',w)
  self.assertIn('Owner.GetWorld()->LineTraceSingleByChannel(FirstHit,C.Eye,C.Bed+Direction*3.',w)
  self.assertIn('actual_underwater_transport_claim=0',w)
  self.assertIn('STUDIO_FRESHWATER_SUBMERGED_FRAME',u)
  self.assertIn('actual_camera_submerged=1 actual_transport_claim=0',u)
  self.assertIn('if(!V.Submerged)UE_LOG(LogTemp,Display,TEXT("STUDIO_CLEAR_FILM_SIGHTLINE_FRAME',u)
if __name__=='__main__':unittest.main()

import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
W=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text(encoding='utf8')
U=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8')
class ActualLongRoute(unittest.TestCase):
 def test_native_physical_long_route(self):
  self.assertIn('LongHanami?Role::Yoshino:Role::OakCohort',W)
  self.assertIn('MW::Plan(Habitat,Edge,OakNear',W)
  self.assertIn('STUDIO_HANAMI_LONG_RESIDENT frame=',W)
  self.assertIn('Contact.Water.Valid||FVector2D::Distance(M,Route.Points[Leg])>.75',U)
  self.assertIn('Walk<200.||Walk>300.',U)
  self.assertIn('actual resident dry capsule segment obstructed',U)
  self.assertIn('STUDIO_HANAMI_LONG_PASS frame=',U)
  self.assertIn('static FORCENOINLINE bool StudioMixedHanamiWalkStep',U)
  self.assertIn('return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now',U)
  long=U[U.index('if(LongHanami){'):U.index('if(!LongHanami&&((Hanami?Station')]
  self.assertNotIn('TeleportTo',long);self.assertNotIn('RequestScreenshot',long)
if __name__=='__main__':unittest.main()

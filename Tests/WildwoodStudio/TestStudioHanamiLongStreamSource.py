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
  self.assertIn('ROOT04_PRIVATE_TRACE_V1',W)
  self.assertIn('20798b4b1c2d8fc6384b01b406cfb9123a3a4144',W)
  self.assertIn('STUDIO_HANAMI_LONG_HITCH frame=',U)
  self.assertIn('near2_ids=%016llx canopy2_ids=%016llx',W)
  self.assertIn('OwnerTrace&&Leg==Route.Points.Num()-1&&!FullResident',U)
  self.assertIn('static FORCENOINLINE bool StudioMixedHanamiWalkStep',U)
  self.assertIn('return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now',U)
  long=U[U.index('if(LongHanami){'):U.index('if(!LongHanami&&((Hanami?Station')]
  self.assertNotIn('TeleportTo',long);self.assertNotIn('RequestScreenshot',long)
if __name__=='__main__':unittest.main()

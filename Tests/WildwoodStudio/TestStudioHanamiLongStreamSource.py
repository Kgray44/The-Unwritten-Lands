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
  self.assertIn('ROOT04_PRIVATE_DRY_ENDPOINTS_V2',W)
  self.assertIn('1b39ca7af06ef629a6fea4a16c3fb0dd0fdce54e',W)
  self.assertIn('STUDIO_HANAMI_LONG_HITCH frame=',U)
  self.assertIn('near2_ids=%016llx canopy2_ids=%016llx',W)
  self.assertIn('OwnerTrace&&Leg==Route.Points.Num()-1&&!FullResident',U)
  self.assertIn('static FORCENOINLINE bool StudioMixedHanamiWalkStep',U)
  self.assertIn('return StudioMixedHanamiWalkStep(*this,Args,PC,Walker,Site,Now',U)
  long=U[U.index('if(LongHanami){'):U.index('if(!LongHanami&&((Hanami?Station')]
  self.assertNotIn('TeleportTo',long);self.assertNotIn('RequestScreenshot',long)
 def test_exact_native_prefix_backtrack_separate_scope(self):
  self.assertIn('ROOT04_PRIVATE_NATIVE_PREFIX_V3',W)
  self.assertIn('14417e02bec5f71502fde671b90fcb261f19e45a',W)
  self.assertIn('for(int32 I=24;I>=0;--I)',W)
  self.assertIn('native_prefix_backtrack=1 source_points=26',W)
  self.assertIn('Route.Points.Num()!=51||Route.Length<100.||Route.Length>120.',U)
  self.assertIn('Route.Points.Num()!=58||Route.Length<120.||Route.Length>135.',U)
  proof=(R/'Tests/WildwoodStudio/StudioHanamiLongStreamEvidence.py').read_text()
  self.assertIn('(4 if prefix else 6)',proof)
  self.assertIn("route[26:]]==[x['xy']for x in route[:25]][::-1]",proof)
  compile(proof,'<actual parser>','exec')
if __name__=='__main__':unittest.main()

import math,pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Fixed(unittest.TestCase):
 def test_actual_f8ad_point_must_not_be_recentered(self):
  wet=(6.059606,-80.926886)
  origin=tuple(math.floor(x/8)*8.-32. for x in wet)
  self.assertEqual(origin,(-32.,-120.))
  old=tuple(v+32.+.1 for v in origin)
  self.assertAlmostEqual(old[0],.1);self.assertAlmostEqual(old[1],-87.9)
  self.assertGreater(math.dist(wet,old),9.)
  t=(R/"StudioSurfaceWindTextureNative.h").read_text()
  self.assertIn("FVector Focus=Center;",t)
  self.assertIn("if(!Detail&&!ArtLocalScope(Isle.GetWorld(),Isle.HasAuthority())&&After!=INDEX_NONE)",t)
  self.assertIn("Focus.X=(X+.1)*100.;Focus.Y=(Y+.1)*100.;",t)
  self.assertIn("BuildOwnerGrid(Isle,Focus,New)",t)
 def test_explicit_center_holds(self):
  t=(R/"StudioSurfaceWindNative.h").read_text()
  self.assertIn("if(!CenterNode.Valid||!CenterNode.Wet||!CenterNode.Id.Valid())",t)
  self.assertIn("STUDIO_HANAMI_ART_LOCAL_WATER_CENTER_HOLD",t)
  self.assertIn("return Valid&&Grid.WetCount>=2;",t)
  self.assertIn("!(N.Id==CenterNode.Id)",t)
if __name__=="__main__":unittest.main()

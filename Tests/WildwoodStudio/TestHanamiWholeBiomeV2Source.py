from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class WholeBiomeV2(unittest.TestCase):
 def test_explicit_version_preserves_existing_recipe(self):
  p=ROOT/'Source/UnwrittenLands/WildwoodStudio'; n=(p/'HanamiMappedBiome.h').read_text();world=(p/'StudioWorld.cpp').read_text();route=(p/'StudioRoute.h').read_text()
  self.assertIn('AuthorRosewaterMap(Terrain,A,Surface)',n);self.assertIn('R.Name="rosewater-hollow-v2"',n)
  self.assertIn('Whole?Unwritten::Hanami::AuthorRosewaterWholeMap(Spec,Anchors,Layout,Sample):Unwritten::Hanami::AuthorRosewaterMap(Spec,Anchors,Sample)',world)
  self.assertIn('HanamiMappedV2Requested()',route);self.assertIn('StudioHanamiMappedV2=',route);self.assertIn('&&!HanamiYoshinoCommandScope()',route)
 def test_actual_physical_shared_geometry_and_source_test(self):
  p=ROOT/'Source/UnwrittenLands/WildwoodStudio'; n=(p/'HanamiMappedBiome.h').read_text();t=(ROOT/'Tests/WildwoodStudio/HanamiRosewaterWholeBiomeV2.cpp').read_text()
  for x in ('Layout.Seed!=Terrain.Seed','Dry(Q)&&Q.DrainageDistanceM>=3.','Distance(P,A.IslandCrown)-18.','R.Fingerprint(Terrain)','F::Meadow','F::Clearing'): self.assertIn(x,n)
  for x in ('A::PlanTile(Population.Seed(T.Seed)','A::Owns(P,X,Y)','A::Safe(S,.60,1.9)','CorrectSeat(P.X,P.Y,S)','Clear(P)','DistrictFraction>=.15','TotalCherry>=40','Island.Cherry>=1','West.Cherry>=12','East.Cherry>=12','Grove.first>0&&Bank.first>0'):self.assertIn(x,t)
if __name__=='__main__':unittest.main()

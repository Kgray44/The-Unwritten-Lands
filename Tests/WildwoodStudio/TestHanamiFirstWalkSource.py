from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class HanamiSource(unittest.TestCase):
 def test_separate_study_not_cherry_or_native_route(self):
  route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text();self.assertIn('WayfinderTest-Studio-Coverage-Biome-HanamiSource-',route);self.assertIn('StudioHanamiSourceStudy=',route);self.assertIn('StudioBiomePopulationTrial',route)
  world=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text();a=world.split('    if(HanamiStudy||HanamiNative){')[1].split('const FString File=')[0]
  for x in ('Run.Field.SampleMesh','Unwritten::Hanami::Discover','Run.Biome.Begin','Run.Biome.Seed','native_cherry_assets=0','native_walk_qualified=0','lake_qualified=0','island_qualified=0','petals=0','signature_assets_unbound=1','release=0'):self.assertIn(x,a)
  for x in ('LoadObject','NewObject','AddInstance','SetTerrain'):self.assertNotIn(x,a)
 def test_actual_asset_gate_and_contact(self):
  p=(ROOT/'Source/UnwrittenLands/WildwoodStudio/HanamiFloralHabitat.h').read_text();
  for x in ('ActualBranchMotion','ActualCollisionFit','ActualDrySeat','ExistingPopulationReserved','VariantIdentity!=young.VariantIdentity','RealOccupiedSpray','ActualBranchPoint','PetalAppearanceAdmitted','AlreadyReleased','Remaining','SharedAirMps'):self.assertIn(x,p)
 def test_shared_biome_grammar(self):
  p=(ROOT/'Source/UnwrittenLands/WildwoodStudio/HanamiFirstWalk.h').read_text();
  for x in ('StudioBiomeRecipe.h','Map::Recipe','RealWater','DryLine','YoshinoLineage','Fingerprint(terrain)','Map::FamilyNames','native'):self.assertIn(x,p if x!='native' else p.lower())
if __name__=='__main__':unittest.main()

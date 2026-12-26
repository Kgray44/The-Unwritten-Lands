from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestMappedWoodland(unittest.TestCase):
 def test_selection(self):
  x=(S/'StudioWorld.cpp').read_text(encoding='utf8');
  for y in ['HanamiMappedWoodland::Eligible(Q,H)','WoodlandMetrics.HanamiLushGuild=false','STUDIO_MAPPED_WOODLAND_PLANNED_ROOT','Counts.Suitable()','STUDIO_MAPPED_WOODLAND_ACTUAL_ROOT','Item.PhysicalCollider->IsQueryCollisionEnabled()','Skin->GetInstanceTransform(Item.SkinId,Pose,true)']:self.assertIn(y,x)
 def test_distinct_human_site(self):
  x=(S/"StudioWorld.cpp").read_text(encoding="utf8");self.assertIn("DistinctThreeFamilies(PlannedCherry,PlannedSpruce,PlannedAspen)",x);self.assertIn("DistinctThreeFamilies(ActualCherry,ActualSpruce,ActualAspen)",x);self.assertIn("population_unchanged=1 release=0",x);self.assertIn("X==-72&&Y==-72",x)
 def test_scope(self):
  x=(S/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8');self.assertIn('HasMappedWoodland',x);self.assertIn('-MappedWoodland-',x);self.assertIn('mapped_woodland_fixture_only',x)
  n=(S/'ForestArtNative.cpp').read_text(encoding='utf8');self.assertEqual(n.count('WildwoodStudio::HanamiPreview02MappedWoodlandScope()'),2)
 def test_rules(self):
  x=(S/'HanamiMappedWoodland.h').read_text(encoding='utf8');
  for y in ['Mapped.CanopyPotential>=.35','Mapped.Biome.Density>=.34','Mapped.Biome.Closure>=.53','MinimumMature=3','MinimumForward=2','Physical.DrainageDistanceM>=1.9']:self.assertIn(y,x)
if __name__=='__main__':unittest.main()

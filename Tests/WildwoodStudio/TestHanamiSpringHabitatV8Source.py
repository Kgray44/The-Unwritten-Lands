import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class V8Source(unittest.TestCase):
 def test_opt_in_and_existing_owners(self):
  r=(ROOT/'StudioRoute.h').read_text(encoding='utf8');w=(ROOT/'StudioWorld.cpp').read_text(encoding='utf8');f=(ROOT/'ForestArt.h').read_text(encoding='utf8');n=(ROOT/'ForestArtNative.cpp').read_text(encoding='utf8')
  self.assertIn('HanamiMappedV7Requested()||!HanamiYoshinoCommandScope()',r)
  self.assertIn('Contains(TEXT("-V8Habitat-"),ESearchCase::CaseSensitive)',r)
  self.assertIn('!HanamiSpringHabitatV8Scope()))return false;',r)
  self.assertIn('Run.Crowns.GrassSwardTier=WildwoodStudio::HanamiSpringHabitat::SwardTier',w)
  self.assertIn('AppendShadeUnderstory(plan,seed,sample,Accept,*metrics,crowns,midstory);',f)
  self.assertIn('AppendGrassSward(plan,seed,sample,Accept,*metrics,crowns,midstory);',f)
  self.assertIn('||HanamiSpringHabitatV8Scope()',n)
  self.assertIn('Plan.Items.size()-SwardCount>TileBudget',n)
 def test_existing_identity_and_no_other_activation(self):
  f=(ROOT/'ForestArt.h').read_text(encoding='utf8');h=(ROOT/'HanamiSpringHabitatV8.h').read_text(encoding='utf8')
  self.assertIn('p.Scale=S;++plan.HanamiV8FernAdjusted',f);self.assertIn('H.Biome.HanamiFloor>=.65',h)
  self.assertIn('H.WaterDepthM<=.001',h);self.assertIn('Light>=.62',h);self.assertIn('Light<=.66',h)
  self.assertNotIn('/Game/',h);self.assertNotIn('SetVectorParameter',h)
if __name__=='__main__':unittest.main()

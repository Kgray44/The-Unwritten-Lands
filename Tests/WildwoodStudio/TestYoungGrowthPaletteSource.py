import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
S=(R/'Source/UnwrittenLands/WildwoodStudio/YoungGrowthPalette.h').read_text(encoding='utf8')
class YoungGrowth(unittest.TestCase):
 def test_unapproved_and_halo_fail_closed(self):
  self.assertIn('if(!privateApproved||!haloComplete)return out;',S)
  self.assertIn('Stage==Proof::OpticalAndPhysicalApproved',S)
  self.assertIn('if(!support(q,f,site)||!clear(q,f))continue;',S)
 def test_preserved_old_canonical_and_deterministic_seams(self):
  self.assertIn('const ForestArt::TilePlan& tile',S)
  self.assertIn('p.Kind==Role::AspenYoung||p.Kind==Role::AlderYoung',S)
  self.assertIn('p.Id=Mix(base^child^0x594348ull)',S)
  self.assertIn('if(localX<1.||localX>TileM-1.||localY<1.||localY>TileM-1.)continue;',S)
  self.assertIn('p.Scale=1.',S)
  self.assertIn('for(const auto& other:halo)',S)
if __name__=='__main__':unittest.main()

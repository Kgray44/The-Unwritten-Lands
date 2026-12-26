from pathlib import Path
import unittest
class ForestSubstrateRaw(unittest.TestCase):
 def test_existing_exact_scope_extended(self):
  p=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp"
  s=p.read_text()
  self.assertIn('TerrainRoleScope&&TerrainRawScope&&(Region==0||Region==1||Region==2)&&FParse::Param(Args,TEXT("StudioHanamiPreview02RichMapComposite"))',s)
  self.assertIn('!TerrainRawScope||!TerrainRoleScope||(Region!=0&&Region!=1&&Region!=2)',s)
  self.assertIn('mode1_soil_litter_leaf=1 mode2_needle_rock_moss=1 visual_claim=0 release=0',s)
if __name__=="__main__":unittest.main()

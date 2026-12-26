from pathlib import Path
import unittest
class ForestOpticalMaterialRaw(unittest.TestCase):
 def test_actual_linear_plane(self):
  p=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp"
  s=p.read_text()
  self.assertIn('B.Name!=FName(TEXT("GBufferB"))||B.Format!=int32(PF_B8G8R8A8)||B.SRGB',s)
  self.assertIn('!Save(B,TEXT("B"))',s)
  self.assertIn('STUDIO_HANAMI_SUBSTRATE_WIDE_MATERIAL',s)
  self.assertIn('decoded=0 no_light_change=1 release=0',s)
  self.assertIn('if(Expected==0)',s)
if __name__=="__main__":unittest.main()

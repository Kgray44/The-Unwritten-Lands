from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class T(unittest.TestCase):
 def test_raw_same_family_and_storage(self):
  a=(R/'Source/UnwrittenLands/Radiance/HanamiTerrainRawRender.h').read_text()
  self.assertIn('GBufferATexture,(*T)->GBufferBTexture,(*T)->GBufferCTexture,(*T)->SceneColorTexture,(*T)->SceneDepthTexture',a)
  self.assertIn('V.UnscaledViewRect!=Rect',a);self.assertIn('TexCreate_SRGB',a);self.assertIn('GetPreExposure()',a)
  self.assertIn('Ptr+Y*Pitch*B,W*B',a)
  w=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  self.assertIn('TerrainRawScope&&Region==4',w);self.assertIn('decoded_material_claim=0',w)
  self.assertIn('TerrainRawDone=true',w);self.assertIn('preserve the true earlier Wide request provenance',w)
 def test_private_scope(self):
  n=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('TerrainRaw&&(!HasRichVisual||!HasLandscapeGeo||LandscapePhoto',n)
  self.assertIn('terrain_raw_rich_geo_only',n)
if __name__=='__main__':unittest.main()

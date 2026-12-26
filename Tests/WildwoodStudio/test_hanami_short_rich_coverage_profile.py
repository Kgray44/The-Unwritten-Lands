import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class ShortRichCoverage(unittest.TestCase):
 def test_closed_typed_short_profile(self):
  ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  native=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  guard=native[native.index('const bool ShortRichCoverage='):native.index(' // Independent feature arms')]
  self.assertIn('Coverage&&bFixtureProfile',guard)
  for flag in ('richvisual','mappedwoodland','terrainraw','grouped'):self.assertIn('studiohanamipreview02'+flag,guard)
  self.assertIn('Coverage==Menu',guard);self.assertIn('!ShortRichCoverage',guard)
  start=ui[ui.index('bool AWayfinderHUD::StudioCoverageStep(float)'):ui.index('if(FParse::Param(Args,TEXT("StudioClovirenLifecycleWitness")))')]
  for s in ('D:/UnwrittenLands/Tests','HanamiPreview02RichVisual()','HanamiPreview02MappedWoodlandScope()','StudioHanamiPreview02TerrainRaw','HanamiPreview02GroupedScope()','WildwoodStudioCoverage','WaymarkTest','RenderOffscreen'):self.assertIn(s,start)
if __name__=='__main__':unittest.main()

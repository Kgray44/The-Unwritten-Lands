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
 def test_population_and_stream_owner_same_short_route(self):
  w=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  guard=w[w.index('const bool ShortRichCoverage='):w.index('// No competing experimental')]
  for s in ('HanamiNative&&!HanamiStudy','HanamiPreview02Scope()','HanamiPreview02RichVisual()','HanamiPreview02MappedWoodlandScope()','HanamiPreview02GroupedScope()','StudioHanamiPreview02TerrainRaw','D:/UnwrittenLands/Tests'):self.assertIn(s,guard)
  self.assertIn('!Attended&&!ShortRichCoverage&&!FPaths::GetCleanFilename(Dir)',w)
  self.assertIn('ShortRichCoverage&&FPaths::IsSamePath(StreamDir,Dir)',w)
if __name__=='__main__':unittest.main()

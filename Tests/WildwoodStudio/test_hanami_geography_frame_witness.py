import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class GeoFrameWitness(unittest.TestCase):
 def test_deferred_exact_wall_samples(self):
  s=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  window=s[s.index('    case 3:\n    {\n        // Sample actual engine-frame cadence'):s.index('    case 4:',s.index('    case 3:\n    {\n        // Sample actual engine-frame cadence'))]
  self.assertIn('Wall.Add((Now-PriorWall)*1000.)',window)
  self.assertIn('GeoFrameWitness.Add(FGeoFrameWitness{Frame,PriorFrame,(Now-PriorWall)*1000.',window)
  self.assertIn('if(Wall.Num()<180)return true;',window)
  self.assertLess(window.index('STUDIO_COVERAGE_PERF'),window.index('STUDIO_COVERAGE_FRAME_WITNESS'))
  self.assertIn('Rank>=2&&S.WallMs<25.',window)
  self.assertIn('FScreenshotRequest::IsScreenshotRequested()',window)
  self.assertIn('counters_latest=1 deferred=1',window)
  self.assertIn('const bool GeoFrameWitnessScope=WildwoodStudio::HanamiPreview02GroupedScope();',s)
  self.assertIn('GeoWideRequestFrame=GFrameCounter;GeoWideRequestWall=FPlatformTime::Seconds();',s)
if __name__=='__main__':unittest.main()

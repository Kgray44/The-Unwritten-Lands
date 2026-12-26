import math,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
class T(unittest.TestCase):
 def test_expected_grid(self):
  f=lambda x,y:(math.floor(x/4)*4-16,math.floor(y/4)*4-16)
  self.assertEqual(f(20,8),(4,-8));self.assertEqual(f(0,-.288469),(-16,-20));self.assertEqual(f(-.1,.1),(-20,-16))
  a=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindTextureNative.h').read_text();b=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h').read_text();c=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindNative.h').read_text()
  self.assertIn('std::floor(CenterY/GridSpacingM)*GridSpacingM-4.*GridSpacingM',b);self.assertIn('Grid.Build(MappedWaveNative::State.Center.X*.01,MappedWaveNative::State.Center.Y*.01,Time,Sample,4.)',c)
  self.assertIn('std::floor(ExpectedCenter.Y/4.)*4.-16.',a);self.assertIn('A.OriginX==ExpectedOrigin.X&&A.OriginY==ExpectedOrigin.Y&&B.OriginX==ExpectedOrigin.X&&B.OriginY==ExpectedOrigin.Y',a)
  self.assertIn('A.DisplayDelayS==.25&&B.DisplayDelayS==.25',a);self.assertIn('!MappedWaveNative::Prepared(Isle.GetWorld())',a);self.assertIn('ExpectedCenter(20.,8.)',a)
if __name__=='__main__':unittest.main()

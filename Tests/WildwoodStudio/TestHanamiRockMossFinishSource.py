import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiRockMossFinish import HLSL,finish
class T(unittest.TestCase):
 def test_physical_gates(self):
  self.assertEqual(finish(.9,.9,.1,0.,1.,1.),0.) # wet/hard cliff map zero
  self.assertEqual(finish(.9,0.,.1,.9,1.,1.),0.) # exposed/open
  self.assertEqual(finish(.1,.9,.1,.9,1.,1.),0.) # dry
  self.assertEqual(finish(.9,.9,.9,.9,1.,1.),0.) # exposed
  self.assertEqual(finish(.9,.9,.1,.9,1.,0.),0.) # inert
  self.assertGreater(finish(.9,.9,.1,.9,1.,1.),.9)
 def test_source_pbr_and_independent_scope(self):
  self.assertEqual(HLSL.count('repeatField.sample3('),12);self.assertIn('GreenMossUV=UV0*4.444444444',HLSL);self.assertIn('RockUV=UV0*0.666666667',HLSL);self.assertIn('RockP.rg=lerp(RockP.rg,GreenMossP.rg,RockMossAmount)',HLSL);self.assertIn('float3(RockW,RockW*RockMossAmount,RockMossAmount)',HLSL)
  n=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text();self.assertIn('rock_moss_finish_rich_raw_only',n)
if __name__=='__main__':unittest.main()

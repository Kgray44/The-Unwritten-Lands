import sys,unittest,math
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiMappedPigment import weights,HLSL,BASE,BLOCK,needle
class Mapped(unittest.TestCase):
 def test_control_and_absent_map(self):
  w=(.2,.3,.16,.14,.08,.07,.05)
  self.assertEqual(weights(w,.86,.6,.1,.9,.8,.7,0),w)
  self.assertEqual(weights(w,.86,.6,.1,0,.8,.7,1),w)
 def test_open_actual_map_role(self):
  w=(.2,.3,.16,.14,.08,.07,.05)
  a=weights(w,.86,.3,.1,.95,.8,.7,1);b=weights(w,.86,.8,.1,.95,.2,.7,1)
  self.assertGreater(a[6],b[6]);self.assertGreater(a[6],.25);self.assertLess(a[3],w[3])
  self.assertAlmostEqual(sum(a),1);self.assertEqual(a[4:6],w[4:6])
 def test_partition_and_no_tint(self):
  for m in (0,.3,.86,1):
   for c in (0,.3,.6,1):
    for r in (0,.3,.9,1):
     w=(.2,.3,.16,.14,.08,.07,.05)
     a=weights(w,m,c,r,.95,.8,.7,1);self.assertAlmostEqual(sum(a),1);self.assertTrue(all(v>=0 for v in a));self.assertEqual(a[4:6],w[4:6])
  self.assertEqual(HLSL.replace(BLOCK,''),BASE);self.assertIn(needle,HLSL)
 def test_native_only_explicit(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('V.Channel||V.WaterM>V.HeightM+.001f',s);self.assertIn('Section->ProcVertexBuffer[Index].UV2.Equals',s)
  self.assertIn('MapPigmentUV,{},Colors,Tangents,true',s)
  self.assertIn('Site.Biome.HanamiFloor',s);self.assertIn('Site.Biome.Grass',s)
  t=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiSpringFloorScope.h').read_text()
  self.assertIn('HanamiAttendedPreviewRequested()',t);self.assertIn('StudioHanamiMappedPigment=',t)
if __name__=='__main__':unittest.main()

import unittest,sys,random,math
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiHabitatMosaic import weights,HLSL
from StudioHanamiMappedPigment import HLSL as OLD,BLOCK
class Habitat(unittest.TestCase):
 def test_exact_control_and_rock(self):
  rand=random.Random(321)
  for j in range(1000):
   w=[rand.random()for _ in range(7)];w=[x/sum(w)for x in w];m,c,r,e,field,grass=[rand.random()for _ in range(6)]
   x,y=rand.uniform(-256,256),rand.uniform(-256,256)
   self.assertEqual(weights(w,m,c,r,e,x,y,field,grass,0),tuple(w))
   a=weights(w,m,c,r,e,x,y,field,grass,1)
   self.assertAlmostEqual(sum(a),1.);self.assertEqual(a[4],w[4]);self.assertTrue(all(k>=0 for k in a))
 def test_core_mosaic_not_mild_tint(self):
  w=(.50,.18,.12,.10,.04,.03,.03)
  openmax=shademax=0
  for x in range(-20,21):
   for y in range(-20,21):
    a=weights(w,.80,.0,.05,.7,x,y,1.,1.,1.)
    b=weights(w,.90,.8,.05,.05,x,y,1.,0.,1.)
    openmax=max(openmax,a[6]);shademax=max(shademax,b[1]+b[5])
  self.assertGreater(openmax,.90)
  self.assertGreater(shademax,.85)
 def test_same_real_shader_inputs_and_owner(self):
  start=OLD.index(BLOCK);end=start+len(BLOCK)
  self.assertTrue(HLSL.startswith(OLD[:start])and HLSL.endswith(OLD[end:]))
  self.assertIn('RockW',HLSL);self.assertIn('Ground037',(R/'Tools/Verdant/Studio/StudioHanamiSpringFloorMaterial.py').read_text())
  native=(R/'Source/UnwrittenLands/WildwoodStudio/StudioGroundLifeNative.h').read_text()
  for s in ('HanamiDuff&&','MappedArm!=1','Surface.LineTraceComponent','GetInstanceTransform','STUDIO_HANAMI_HABITAT_DUFF_TILE','cherry_leaf_claim=0'):
   self.assertIn(s,native)
  world=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  for s in ('H.Biome.HanamiFloor<.28','H.Biome.Grass>.65','H.WaterDepthM>.001','ClearLeg(Run.HanamiWalk.Grove,Run.HanamiWalk.Bank)'):
   self.assertIn(s,world)
if __name__=='__main__':unittest.main()

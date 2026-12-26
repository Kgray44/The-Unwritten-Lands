import unittest,random,sys
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiMeadowSurface import HLSL,BASE,weights,surface_weight,SOURCE_ID,TILE_M
class MeadowSurface(unittest.TestCase):
 def test_conservation_and_original_control(self):
  rng=random.Random(31)
  for _ in range(1000):
   w=[rng.random()for i in range(7)];w=[x/sum(w)for x in w];args=[rng.random()for i in range(6)]
   self.assertEqual(weights(w,*args,0.),tuple(w)+(0.,))
   a=weights(w,*args,1.)
   self.assertAlmostEqual(sum(a),1.);self.assertEqual(a[4],w[4]);self.assertTrue(all(x>=0 for x in a))
 def test_living_only_true_open_eligible_habitat(self):
  self.assertAlmostEqual(surface_weight(1,1,0,.8,0,1,1),.95)
  for args in [(0,1,0,.8,0,1,1),(1,0,0,.8,0,1,1),(1,1,.85,.8,0,1,1),(1,1,0,.1,0,1,1),(1,1,0,.8,.7,1,1)]:
   self.assertEqual(surface_weight(*args),0)
  self.assertGreater(surface_weight(1,1,.25,.8,0,.1,1),.65)
 def test_actual_pbr_source_not_global_tint(self):
  self.assertEqual(SOURCE_ID,'Grass001');self.assertEqual(TILE_M,1.4)
  for x in ('MeadowBase.SampleGrad','MeadowNormal.SampleGrad','MeadowORH.SampleGrad','MeadowUV=UV0*1.428571429','(1.-RockW)*HMeadow','SurfaceNormal=normalize','return saturate(base*wetDiffuse)'):
   self.assertIn(x,HLSL)
  self.assertIn('HDuffTransfer',HLSL)
  root=R/'Source/UnwrittenLands/WildwoodStudio'
  g=(root/'StudioGroundNative.cpp').read_text()
  for x in ('MeadowMatches(Current,float(MeadowArm))','Witness.Bindings==(MeadowArm>=0?24:21)','T_Grass001Base.T_Grass001Base','T_Grass001Normal.T_Grass001Normal','T_Grass001ORH.T_Grass001ORH'):
   self.assertIn(x,g)
  scope=(root/'StudioHanamiSpringFloorScope.h').read_text();self.assertIn('MeadowSurfaceArm>=0&&(Arm!=1',scope);self.assertIn('!Mosaic||Duff',scope)
 def test_open_meadow_optics_keep_population_scope(self):
  route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
  scope=route.split('inline bool HanamiOpenMeadowWalkScope()',1)[1].split('inline bool HanamiThe8CResearchScope()',1)[0]
  for x in ('OrdinarySurface=!MeadowSurface','!Mapped','!Mosaic','GreenSurface=MeadowSurface','MappedArm==TEXT("candidate")','MeadowArm==TEXT("control")','MeadowArm==TEXT("candidate")','OrdinarySurface||GreenSurface','!FParse::Param(Args,TEXT("StudioHanamiPhysicalGroundRelief"))','!FParse::Param(Args,TEXT("StudioHanamiHabitatDuff"))','!FParse::Param(Args,TEXT("StudioHanamiThe8CResearch"))','-OpenMeadowWalk-','-MeadowSurface-','-MappedPigment-','-HabitatMosaic-'):
   self.assertIn(x,scope)
  self.assertIn('HanamiMeadowIrregularScope()',scope)
 def test_native_project_scope_distinct_value_identifiers(self):
  route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
  self.assertEqual(route.count('FString MeadowSurfaceValue;'),1)
  self.assertEqual(route.count('FString MeadowValue;'),1)
  self.assertIn('TEXT("StudioHanamiMeadowSurface="),MeadowSurfaceValue',route)
  self.assertIn('TEXT("StudioHanamiMeadowV9="),MeadowValue',route)
if __name__=='__main__':unittest.main()

from pathlib import Path
import math,unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class TestPrior(unittest.TestCase):
 def test_native_preview_uses_actual_owner_not_material(self):
  p=(R/'StudioWaveActionPreviewNative.h').read_text(encoding='utf-8-sig');s=(R/'StudioSurfaceWindTextureNative.h').read_text()
  for t in ('Isle.StudioGround(World,Floor,&Wet,nullptr)','SurfaceWind::DetailScope(Isle)','-WaveAction-','WaveAction::FromOwner','Study.Observe(*Snap)','measured_inland=0 renderer_bound=0','seed_source=%d'):
   self.assertIn(t,p)
  self.assertNotIn('SetScalarParameterValue',p)
  self.assertIn('if(WaveActionPreviewNative::Requested())WaveActionStudy.Observe(Isle,New)',s)
 def test_independent_photo_and_wave_private_scope(self):
  p=(R/'StudioWaveActionPreviewNative.h').read_text();d=(R/'StudioDuffBedsScope.h').read_text();route=(R/'StudioRoute.h').read_text()
  for t in ('StudioDuffBedsMaterial','StudioDuffBedsGeometry','StudioPhotographicReliefTrial','StudioPhotographicReliefWitness','StudioPhotographicReliefUVRebase','StudioBermudaMediumSward','StudioDuffTileableRockTrial'):
   self.assertIn('TEXT("'+t+'")',p);self.assertIn('TEXT("'+t+'")',route)
  for t in ('StudioWaveActionPreview','StudioWaveActionLinearSeed'):
   self.assertIn('TEXT("'+t+'")',d);self.assertIn('TEXT("'+t+'")',route)
 def test_source_prior_causal_spectral_contract(self):
  p=(R/'StudioWaveActionPreview.h').read_text(encoding='utf-8-sig')
  for t in ('EquilibriumB=.052,SaturationB=.0046','std::sqrt(std::max(0.,Cos))','Air.FetchM/Group(I)','WindGrowth(I,*U,Air.WX,Air.WY)-ViscousRate(I)','TargetVariance*Fill*EnergyPerSlopeVariance(I)/Omega(I)','Current.Seconds','auto Force=Previous','LastForcingSeconds=Previous.Seconds','Held=true','MeasuredInland=false','return Partition(*S'):
   self.assertIn(t,p)
 def test_theoretical_fetch_fill_bounded(self):
  k=2*math.pi/.155;u=.1365
  B=min(.0046,.052*u*math.sqrt(k/9.80665))
  self.assertAlmostEqual(B,.0046)
  fill=lambda f,rate,c:-math.expm1(-rate*f/c)
  self.assertEqual(fill(0,.03,.25),0.)
  self.assertTrue(0<fill(.5,.03,.25)<fill(12,.03,.25)<fill(12,.07,.25)<1.)
if __name__=='__main__':unittest.main()

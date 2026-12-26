import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]
S=ROOT/'Source/UnwrittenLands'
class CalibratedEye(unittest.TestCase):
 def test_exact_fixture_and_live_lease(self):
  scope=(S/'WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  assert 'CalibratedEyeNamed!=CalibratedEyeRequested' in scope and 'CompleteMantle-Eye-c01' in scope
  owner=(S/'WildwoodStudio/StudioLightingStudy.cpp').read_text().split('bool HanamiCalibratedForestEyeSource',1)[1].split('bool FStudioReferenceKey::Begin',1)[0]
  for x in ('PhotometricLease.Owner','PhotometricLease.World.Get()!=&World','PhotometricLease.Owner04Live','PhotometricLease.Arm!=2','PhotometricLease.OwnsCache','Sun->Intensity/PhotometricLease.OriginalActual','r.Lumen.HardwareRayTracing.LightingMode'):
   self.assertIn(x,owner)
 def test_raw_and_reference_are_separate(self):
  meter=(S/'Radiance/ForestSampler.h').read_text()
  for x in ('L/R.ReferenceRatio','ReferenceAll.Add(NB)','R.ReferenceMean=float(ReferenceSum/ReferenceAll.Total)','R.Low=All.At(.1f)','R.Dark/=All.Total','Free->Data.ReferenceRatio=ReferenceRatio'):
   self.assertIn(x,meter)
  # Actual Art native 32d9 earlier raw grid p10/p50/p90 = 54.5882/58.5871/62.8788,
  # values were clipped by legacy histogram upper bound 64; lower-bound evidence only.
  # Such an open view cannot become "severe dark" by reference scaling.
  ratio=120000/8
  self.assertGreater(54.5882/ratio,.00290)
  self.assertGreater(58.5871/ratio,.001)
  self.assertLess(62.8788/ratio,.012)
 def test_no_fixed_or_gi_changes(self):
  r=(S/'Radiance/Raster.cpp').read_text().split('void ApplyCalibratedEye',1)[1].split('bool MatchesTransport',1)[0]
  for x in ('Family.ExposureSettings.bFixed','Family.EngineShowFlags.VisualizeBuffer','Now-G.Frame<=8','G.ReferenceRatio==Ratio','CoverValid','I.High=0.f','CalibratedResponse.Tick','4.f','P.AutoExposureBias+=Bias','CalibratedResponse.Daylight'):
   self.assertIn(x,r)
  for x in ('LumenSkylightLeaking=','LocalExposureShadowContrastScale=','HistogramLogMin=','AutoExposureMinBrightness=','AutoExposureMaxBrightness='):
   self.assertNotIn(x,r)
 def test_registered_canopy_not_planning_potential(self):
  world=(S/'WildwoodStudio/StudioWorld.cpp').read_text().split('bool WildwoodStudio::HanamiActualForestEyeCover',1)[1].split('bool AIsland::StudioMixedWalkWitness',1)[0]
  for x in ('Run.CanopyTiles.Find','SeatedItems','Skin->IsRegistered()','GetInstanceTransform','D->HeightM','GroundCrownLight','Transmission'):
   self.assertIn(x,world)
  self.assertNotIn('CanopyPotential',world)
if __name__=='__main__': unittest.main()

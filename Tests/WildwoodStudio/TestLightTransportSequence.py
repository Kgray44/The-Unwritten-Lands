import unittest
from pathlib import Path
import LightTransportSequence as E
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
class TransportSequence(unittest.TestCase):
 def test_restoration_is_not_additive(self):
  rows=[{"name":n,"scene_medians":{k:1. for k in ("p10","p50","p90","ground75","centre75","scene_pre")}} for n in E.NAMES]
  rows[2]["scene_medians"]["p50"]=.2
  r=E.compare(rows);self.assertEqual(r["status"],"MEASURED_PERTURBATIONS");self.assertTrue(r["not_additive_light_channels"]);self.assertEqual(r["relative_to_fixed_baseline"]["NoDirect"]["p50"],.2)
  rows[6]["scene_medians"]["p50"]=2.;self.assertEqual(E.compare(rows)["status"],"RESTORE_UNRESOLVED")
 def test_epoch_readback_and_actual_calibration(self):
  native=(ROOT/"UI/WayfinderStudioLightTransport.cpp").read_text(encoding="utf8");study=(ROOT/"WildwoodStudio/StudioLightingStudy.cpp").read_text(encoding="utf8");raster=(ROOT/"Radiance/Raster.cpp").read_text(encoding="utf8")
  for t in (*E.NAMES,"StudioArrivalResident","ReadStudioTransport(Epoch,A)","A.Mask!=ArmMasks[Arm]","S.Frame<Earliest","GFrameCounter+240","FMath::Log2(1.f/(E*Lmax))","Ordered[10]>Ordered[1]*1.20f","EndTransportSequence","FScreenshotRequest::RequestScreenshot","FVector::Dist(Eye,Camera->GetCameraLocation())>1."):
   # scene frame is referenced directly from A before its alias.
   self.assertIn(t.replace("S.Frame<Earliest","A.Scene.Frame<Earliest"),native)
  for t in ("SequenceEnabled(World)","Arm!=TransportSequence.Arm+1","TransportSequence.Fixed!=FixedEV","TransportSequence.Start=GFrameCounter+1","StudioTransportSequence","Flags.SetDirectLighting(false)","Family.ExposureSettings.FixedEV100=FixedEV"):
   self.assertIn(t,study)
  for t in ("TransportEpoch!=Identity.Epoch","Meter.Observe(Graph,V,false)","S.Frame>=TransportStart","Out.Epoch==ExpectedEpoch","A.PreviousExposure=View->GetLastEyeAdaptationExposure()"):
   self.assertIn(t,raster)
  for t in ("SetIntensity(","SetVolumetricFog(","SetFogDensity(","ColorSaturation", "SaveConfig("):
   self.assertNotIn(t,native)
if __name__=="__main__":unittest.main()

from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class UnifiedArt(unittest.TestCase):
 def test_physical_ground(self):
  s=(R/"StudioWorld.cpp").read_text()
  self.assertIn("ArtMeso=WildwoodStudio::HanamiPreview02ArtOverhaul()",s)
  self.assertIn("MeadowReliefTrial,ArtMeso?&ArtMesoStats:nullptr",s)
  self.assertIn("inherited_hummocks=1 source_relative=1",s)
 def test_transport_actual_lease(self):
  s=(R/"StudioLightingStudy.cpp").read_text()
  self.assertIn("ArtFogPhase=.65f,ArtDirectionalVolume=1.5f,ArtAerosolFactor=.70f",s)
  self.assertIn("HanamiPreview02ArtOverhaul()||HanamiPreview02CompositeSpectrumArm()",s)
  self.assertIn("STUDIO_HANAMI_ART_TRANSPORT_RELEASE",s)
  self.assertIn("actual_gpu_path_pending=1",s)
  self.assertIn("Sun->SetCastRaytracedShadows(ECastRayTracedShadow::Enabled)",s)
  self.assertIn("SetMieScatteringScale(PhotometricLease.ArtMieScatterPrior)",s)
if __name__=="__main__":unittest.main()

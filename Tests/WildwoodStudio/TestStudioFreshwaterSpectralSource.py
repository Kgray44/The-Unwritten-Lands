from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class T(unittest.TestCase):
 def test_original_only_private_scope(self):
  h=(R/'StudioWaterClearFilmWitness.h').read_text()
  self.assertIn('!World||!Authority||!FApp::IsUnattended()||Value!=TEXT("Original")',h)
  self.assertIn('StudioWaterClearFilmSightline',h)
  self.assertIn('-FreshwaterOptics-',h)
  self.assertIn('if(CDOM==FreshwaterSpectral::Arm::Invalid)return Arm::Invalid',h)
  self.assertIn('CDOM==FreshwaterSpectral::Arm::Off?Arm::Ordinary:Arm::Invalid',h)
 def test_exact_original_bind_and_readback(self):
  h=(R/'StudioWaterClearFilmWitness.h').read_text();w=(R/'StudioWorld.cpp').read_text()
  self.assertIn('Before.Equals(FLinearColor(.0033f,.0016f,.0011f,1.f)',h)
  self.assertIn('Scatter.Equals(FLinearColor(.00012f,.00038f,.00044f,1.f)',h)
  self.assertIn('Mid->SetVectorParameterValue(TEXT("AbsorbPerCm"),Expected)',h)
  self.assertEqual(h.count('Mid->SetVectorParameterValue('),1)
  self.assertIn('if(A!=FreshwaterSpectral::Arm::Reference)',h)
  self.assertIn('Absorption.Equals(ExpectedAbsorption,1.e-8f)',h)
  self.assertIn('STUDIO_FRESHWATER_SPECTRAL_BIND',h)
  self.assertIn('actual_chemistry_measured=0',h)
  self.assertIn('WaterClearFilm::ApplyFreshwater(*Sea,ClearFilmArm)',w)
  self.assertIn('STUDIO_FRESHWATER_SPECTRAL_WATER geometry=%08x source_sha1=%s source_vertices=%llu source_faces=%u exact_native_wet_owner=1',w)
  self.assertIn('if(DryValleyWitness||FreshwaterTrial)',w)
  self.assertIn('WaterClearFilm::Arm::Ordinary&&(WaterOpticsTrial||WildwoodStudio::LocalPreviewRequested())',w)
if __name__=='__main__':unittest.main()

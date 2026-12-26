from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class T(unittest.TestCase):
 def test_exact_new_scope(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('LandscapePhoto=HasLandscape&&HasPhotometric',s)
  self.assertIn('!Seen.Contains(TEXT("studiohanamipreview02opticaltriage"))',s)
  self.assertIn('Landscape==HanamiPreview02::LandscapeArm::Candidate&&Requested==GroundGuildCandidate',s)
  self.assertIn('&&HasTriage&&DryValleyWitness&&ContinuousDryValley&&!LandscapeAsync',s)
  self.assertIn('HasCoat||HasContinuity||HasFar||(HasTriage&&!LandscapePhoto)',s)
  self.assertIn('optical_only=1 new_geography_claim=0 new_long_claim=0 owner=0 release=0',s)
  self.assertIn('Requested==Transformation&&GroupMode==TEXT("transformation")&&!HasLandscape',s)
 def test_actual_existing_renderer(self):
  c=(R/'Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp').read_text()
  self.assertIn('B.Intensity=PhotometricSolarSourceLux;Sun->SetIntensity(B.Intensity);',c)
  self.assertIn('Atmosphere->MultiScatteringFactor,1.f',c)
  self.assertIn('GetAtmosphericLightToMatchIlluminanceOnGround(Direction,1.f)',c)
  self.assertIn('measured_field_lux=0',c)
  self.assertIn('if(Owned&&PhotometricLease.Arm==2)',c)
  r=(R/'Source/UnwrittenLands/Radiance/Raster.cpp').read_text()
  self.assertIn('WildwoodStudio::HanamiPreview02ReferenceEV()',r)
  self.assertIn('||WildwoodStudio::HanamiPreview02EyePair()',r)
if __name__=='__main__':unittest.main()

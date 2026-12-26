from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class CompositeSpectrum(unittest.TestCase):
 def test_scope(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('!LushValue&&!PassageValue&&!CompositeSpectrumValue&&!WoodlandMapValue',s)
  self.assertIn('SpectrumRequested!=SpectrumNamed',s)
  self.assertIn('!DisposableFailFast||!LegacyCompactInletProfile||!CompositeCalibrated||TravelGrass||TravelNamed||LowLeafStock||LowLeafNamed||PetalGap||PetalGapNamed||PassageNamed',s)
  self.assertIn('Spectrum-r01',s);self.assertIn('Spectrum-c01',s)
 def test_same_source_radiance(self):
  s=(R/"StudioLightingStudy.cpp").read_text()
  self.assertIn('HanamiPreview02CompositeSpectrumArm()==2||FParse::Param',s)
  self.assertIn('constexpr float NominalSolarKelvin=5772.f',s)
  self.assertIn('same_source_lux=1 original_atmosphere=1 no_grade_change=1 nominal_solar_not_measured=1 release=0',s)
  self.assertIn('B.Intensity=PhotometricSolarSourceLux;Sun->SetIntensity(B.Intensity)',s)
if __name__=="__main__":unittest.main()

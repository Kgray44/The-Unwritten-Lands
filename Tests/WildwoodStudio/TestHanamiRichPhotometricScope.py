from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
class T(unittest.TestCase):
 def test_rich_fixture_only(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
  self.assertIn('RichPhoto=LandscapePhoto&&HasRichVisual',s)
  self.assertIn('(!HasLandscapeGeo&&!RichPhoto)',s)
  self.assertIn('HasHorizon||HasLush||LandscapeSubstrate||(HasPhotometric&&!RichPhoto)',s)
  self.assertIn('STUDIO_HANAMI_RICH_VISUAL_PHOTOMETRIC',s);self.assertIn('visual_optics_only=1 full_group=0 attribution=0 owner=0 release=0',s)
  self.assertIn('solar_spectrum_calibrated_rich_only',s)
 def test_separate_spectral_lease(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioLightingStudy.cpp').read_text()
  self.assertIn('NominalSolarKelvin=5772.f',s)
  self.assertIn('RichSolarSpectrum(Arm)?NominalSolarKelvin:4900.f',s)
  self.assertIn('PhotometricLease.Solar)B.Kelvin=PhotometricLease.OriginalKelvin',s)
  self.assertIn('original_kelvin_restored=%d',s)
  self.assertIn('measured_field_lux=0',s)
if __name__=='__main__':unittest.main()

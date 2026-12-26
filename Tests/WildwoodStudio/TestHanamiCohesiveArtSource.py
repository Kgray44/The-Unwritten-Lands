from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class CohesiveArt(unittest.TestCase):
 def test_exact_disposable_profile(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('ArtRequested=Seen.Contains(TEXT("studiohanamipreview02artoverhaul"))',s)
  self.assertIn('Grouped-InletMeadowRich-Calibrated-EyePair-ArtOverhaul-r01',s)
  b=s.split('const bool CompactArtProfile=',1)[1].split('const bool CompactInletProfile=',1)[0]
  for t in ('ArtNamed&&ArtRequested&&DisposableFailFast&&CompositeCalibrated','!Seen.Contains(TEXT("studiohanamipreview02sharedsward"))','!Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"))','!TravelGrass&&!TravelNamed&&!LowLeafStock&&!LowLeafNamed&&!PetalGap&&!PetalGapNamed&&!DetachedPetals&&!DetachedNamed&&!SpectrumRequested&&!SpectrumNamed&&!PassageRequested&&!PassageNamed','studiohanamipreview02naturalinletbanks','studiohanamipreview02meadowrelief','studiohanamipreview02eyepair'):
   self.assertIn(t,b)
  self.assertIn('if((ArtNamed||ArtRequested)&&!CompactArtProfile)',s)
  self.assertIn('visual_acceptance_pending=1 owner=0 release=0',s)
  owner=s.split('bool ReadPreview04Owner(){',1)[1].split('HanamiPreview02::Mask ReadPreview02()',1)[0];self.assertNotIn('ArtOverhaul',owner)
 def test_shared_actual_source_owners(self):
  h=(R/"StudioHanamiPreview02Native.h").read_text();self.assertIn('FApp::IsUnattended()&&HanamiPreview02RichMapComposite()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02ArtOverhaul"))',h)
  n=(R/"StudioHanamiDetachedPetalsNative.cpp").read_text();self.assertIn('return HanamiPreview02ArtOverhaul()||FParse::Param',n);self.assertIn('!Approved.Active||Approved.Failed',n)
  n=(R/"StudioHanamiDenseLitterNative.h").read_text();self.assertIn('LowLeafStock=HanamiPreview02ArtOverhaul()||FParse::Param',n);self.assertIn('!Oriented||!HanamiPreview02RichMapComposite()',n)
if __name__=="__main__":unittest.main()

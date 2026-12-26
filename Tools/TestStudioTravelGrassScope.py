from pathlib import Path
import unittest
P=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp'
S=P.read_text()
class TravelScope(unittest.TestCase):
 def test_exact_control_candidate(self):
  for t in ('TEXT("StudioHanamiPreview02TravelGrassStock")','TravelGrass-control-r01','TravelGrass-candidate-r01','TravelGrass==TravelCandidateNamed','TravelNamed&&','DisposableFailFast&&CompositeCalibrated','travel_grass_exact_disposable_scope'):
   self.assertIn(t,S)
 def test_no_atlas_or_strip(self):
  block=S.split('const bool CompactTravelProfile=',1)[1].split('const bool CompactInletProfile=',1)[0]
  for t in ('!Seen.Contains(TEXT("studiohanamipreview02sharedsward"))','!Seen.Contains(TEXT("studiohanamipreview02sharedswardfollow"))','!Seen.Contains(TEXT("studiohanamipreview02meadowstripreadback"))','studiohanamipreview02naturalinletbanks','studiohanamipreview02meadowrelief','studiohanamipreview02eyepair'):
   self.assertIn(t,block)
 def test_explicit_ecology_pair(self):
  for t in ('TravelGrass-OakMargin-DryBranches-control-r01','TravelGrass-OakMargin-DryBranches-candidate-r01','Seen.Contains(TEXT("studiohanamipreview02oakmargin"))==TravelEcologyNamed','Seen.Contains(TEXT("studiohanamipreview02drybranches"))==TravelEcologyNamed','both_arms_same_ecology=1 owner=0 release=0'):
   self.assertIn(t,S)
  self.assertLess(len(r'D:\UnwrittenLands\Tests\WayfinderTest-Studio-Review-Preview02-abcd-Grouped-InletMeadowRich-Calibrated-EyePair-TravelGrass-OakMargin-DryBranches-candidate-r01\Saved\Screenshots\StudioCoverageOfftrailWide_TerrainRawMode0_SceneDepth.bin'),260)
 def test_legacy_unchanged(self):
  self.assertIn('LegacyCompactInletProfile=CompactInletNamed&&DisposableFailFast',S)
  self.assertIn('CompactInletNamed&&!LegacyCompactInletProfile',S)
  self.assertIn('CompositeCalibrated!=(CompactCalibratedNamed||TravelNamed||ArtNamed)',S)
  self.assertIn('CompactInletProfile=LegacyCompactInletProfile||CompactTravelProfile',S)
if __name__=='__main__':unittest.main()

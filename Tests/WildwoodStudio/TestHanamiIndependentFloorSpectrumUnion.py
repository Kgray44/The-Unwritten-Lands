from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class SeparateFixtureNames(unittest.TestCase):
 def test_complete_exact_disjoint_scope(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('CompactCalibratedNamed=PassageNamed||LowLeafNamed||PetalGapNamed||SpectrumNamed||DetachedNamed||FixtureLeaf.Equals',s)
  for t in ('PassageRequested!=PassageNamed','SpectrumRequested!=SpectrumNamed','LowLeafStock!=LowLeafCandidateNamed','PetalGap!=PetalGapCandidateNamed','DetachedPetals!=DetachedCandidate','TravelGrass==TravelCandidateNamed','Seen.Contains(TEXT("studiohanamipreview02oakmargin"))==TravelEcologyNamed','Seen.Contains(TEXT("studiohanamipreview02drybranches"))==TravelEcologyNamed'):
   self.assertIn(t,s)
  for n in ('LowLeaf-control-r01','LowLeaf-candidate-r01','PetalGap-control-r01','PetalGap-candidate-r01','Spectrum-r01','Spectrum-c01','Passage-r01','Passage-c01','DetachedPetals-control-r01','DetachedPetals-candidate-r01','TravelGrass-OakMargin-DryBranches-control-r01','TravelGrass-OakMargin-DryBranches-candidate-r01'):
   self.assertEqual(s.count(n),1)
  owner=s.split('bool ReadPreview04Owner(){',1)[1].split('HanamiPreview02::Mask ReadPreview02()',1)[0]
  for t in ('LowLeafStock','PetalGap','CompositeSpectrum','DetachedPetals','StudioHanamiPreview02Passage','TravelGrassStock'):
   self.assertNotIn(t,owner)
 def test_named_candidate_requires_own_exact_flag(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('if((LowLeafStock||LowLeafNamed)&&(!LowLeafNamed||LowLeafStock!=LowLeafCandidateNamed',s)
  self.assertIn('if((PetalGap||PetalGapNamed)&&(!PetalGapNamed||PetalGap!=PetalGapCandidateNamed',s)
  self.assertIn('if((DetachedNamed||DetachedPetals)&&(!DetachedNamed||!LegacyCompactInletProfile||DetachedPetals!=DetachedCandidate||!CompositeCalibrated||TravelNamed||TravelGrass||LowLeafNamed||LowLeafStock||PetalGapNamed||PetalGap||SpectrumNamed||PassageNamed',s)
  self.assertIn('if(SpectrumNamed&&(!DisposableFailFast||!LegacyCompactInletProfile||!CompositeCalibrated||TravelGrass||TravelNamed||LowLeafStock||LowLeafNamed||PetalGap||PetalGapNamed||PassageNamed',s)
if __name__=="__main__":unittest.main()

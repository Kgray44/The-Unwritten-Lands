from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TypedPassage(unittest.TestCase):
 def test_scope(self):
  s=(R/"StudioHanamiPreview02Native.cpp").read_text()
  self.assertIn('!LushValue&&!PassageValue&&!CompositeSpectrumValue&&!WoodlandMapValue',s)
  self.assertIn('PassageRequested!=PassageNamed',s)
  self.assertIn('!DisposableFailFast||!LegacyCompactInletProfile||!CompositeCalibrated||TravelNamed||TravelGrass',s)
  self.assertIn('Passage-r01',s);self.assertIn('Passage-c01',s)
 def test_source_control(self):
  s=(R/"StudioWorld.cpp").read_text()
  self.assertIn('Run.HanamiPassageArm=WildwoodStudio::HanamiPreview02PassageArm()',s)
  self.assertIn('Run.HanamiPassageArm!=1&&(!Valid||KnownIntersection)',s)
  self.assertIn('plan_only=1 native_full_clearance=0 release=0',s)
  self.assertIn('Passage::Private::AProfile',s)
if __name__=="__main__":unittest.main()

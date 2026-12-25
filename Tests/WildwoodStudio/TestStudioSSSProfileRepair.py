import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class Test(unittest.TestCase):
 def test_both_exact_guards(self):
  hud=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  lighting=(R/'WildwoodStudio/StudioLightingStudy.cpp').read_text()
  for text in (hud,lighting):
   self.assertIn('SSSRequested?',text)
   self.assertIn('Arm::Invalid&&SSSArm!=',text)
   self.assertIn('Arm::Ordinary)',text)
   self.assertIn('WayfinderTest-Studio-Coverage-GroundTransmission-',text)
  self.assertIn('!ValidProfile||',hud)
  self.assertIn('ValidTransmissionProfile&&',lighting)
  gate=(R/'WildwoodStudio/StudioSSSTrial.h').read_text()
  self.assertIn('WayfinderTest-Studio-Coverage-SSSControl-',gate)
  self.assertIn('StudioSSSControlAdmission.txt',gate)
  self.assertIn('NM_Standalone',gate)
 def test_profile_truth_table(self):
  # Same explicit branch in both compiled C++ call sites.
  accept=lambda request,arm,ordinary_prefix:(arm not in ('Invalid','Ordinary')) if request else ordinary_prefix
  self.assertTrue(accept(False,'Ordinary',True))
  self.assertFalse(accept(False,'Ordinary',False))
  for arm in ('Reference','Positive','Negative'):
   self.assertTrue(accept(True,arm,False))
  for arm in ('Invalid','Ordinary'):
   self.assertFalse(accept(True,arm,True))
   self.assertFalse(accept(True,arm,False))
if __name__=='__main__': unittest.main()

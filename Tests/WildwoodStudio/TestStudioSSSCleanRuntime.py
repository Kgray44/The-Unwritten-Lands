import ast,re,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
class Test(unittest.TestCase):
 def test_private_scope(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSSSTrial.h').read_text()
  for x in ('StudioGroundSSSCleanControl','StudioGroundSSSCleanFreshSHA=','Fresh.Len()!=64','StudioSSSCleanControlAdmission.txt','WayfinderTest-Studio-Coverage-SSSControl-Clean-','7a527225c0d95b8fb51a1fbe2e48d7cad92b7218','Arm::CleanReference','Arm::CleanPositive','Arm::CleanNegative'):self.assertIn(x,s)
  self.assertEqual(set(re.findall(r'/Game/Foundry/StudioSSSCleanGraph/M_[A-Za-z]+',s)),{'/Game/Foundry/StudioSSSCleanGraph/M_'+role+arm for role in ('Grass','Fern') for arm in ('Positive','Negative')})
 def test_native_and_comparison_hold(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('STUDIO_SSS_CLEAN_PBR',s);self.assertIn('GetOpacityMaskClipValue()',s)
  p=(R/'Tools/Verdant/Studio/StudioGroundTransmissionMacroEvidence.py').read_text();ast.parse(p)
  for x in ('clip[2]=="1"','b[4]==b[5]','ss[1]>=.95 and ss[2]<=.02','source_pbr_parity','class_jaccard"]>=.90','release_eligible":False'):self.assertIn(x,p)
if __name__=='__main__':unittest.main()

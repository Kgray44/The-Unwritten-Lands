import ast,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
class Test(unittest.TestCase):
 def test_scope(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioSSSTrial.h').read_text()
  for a in ['WITH_EDITOR && UE_BUILD_DEVELOPMENT','NM_Standalone','FApp::IsUnattended()','StudioGroundMaterialPhysicsWitness','StudioGroundTransmissionWitness','StudioSSSControlAdmission.txt','83d9efd04c787252422cf9b351fda92638bd4a3b16019c8557da10829a5391d8','Arm::Invalid','Arm::Ordinary']:self.assertIn(a,s)
  self.assertEqual(s.count('/Game/Foundry/StudioSSSDerivative/MI_'),4)
 def test_owner_preview_rejects_trial_even_without_companion_flags(self):
  s=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
  self.assertIn('TEXT("StudioGroundSSSControl")',s)
  self.assertIn('FParse::Value(Args,TEXT("StudioGroundSSSArm="),Value)',s)
  self.assertIn('if(ReviewedV2Requested())return ReviewedV2CommandMask()!=ReviewedPreview::PublicDefault',s)
 def test_bind_and_actual_witness(self):
  d=R/'Source/UnwrittenLands/WildwoodStudio'
  a=(d/'ForestArtNative.cpp').read_text();b=(d/'StudioWorld.cpp').read_text()
  self.assertIn('SSSTrial::Package(SSSArm,K==Role::Grass)',a)
  self.assertIn('SSSArm==SSSTrial::Arm::Invalid)return false',a)
  self.assertIn('GetMaxWorldPositionOffsetDisplacement(),45.f',a)
  for x in ('Proxy->IsNaniteMesh()','GetNaniteOverride()','STUDIO_SSS_CONTROL_RENDER','r.Lumen.HardwareRayTracing','r.Shadow.Virtual.Enable'):self.assertIn(x,b)
  self.assertNotIn('SetDisallowNanite',b)
  self.assertNotIn('SetForceDisableNanite',b)
 def test_evidence(self):
  s=(R/'Tools/Verdant/Studio/StudioGroundTransmissionMacroEvidence.py').read_text();ast.parse(s)
  self.assertIn('assert len(actual)==len(channels)+1',s)
  self.assertIn('assert len(states)==1',s)
  self.assertIn('assert names in (["Reference","Positive","Negative"],["CleanReference","CleanPositive","CleanNegative"])',s)
  self.assertIn('different exact source instance',s)
  self.assertIn('different actual camera or specimen projection',s)
  self.assertIn('"pixel_material_association":False',s)
if __name__=='__main__':unittest.main()

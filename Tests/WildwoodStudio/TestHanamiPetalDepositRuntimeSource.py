from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class DepositRuntime(unittest.TestCase):
 def test_closed_private_selector_and_existing_owner(self):
  p=(R/'StudioHanamiPetalDepositPrivate.h').read_text();self.assertIn('Approved=false',p)
  s=(R/'StudioHanamiPetalDepositScope.h').read_text()
  self.assertIn('!HanamiPreview02PetalDepositUndercoat()||!HanamiPetalDepositPrivate::Approved',s)
  self.assertIn('StudioHanamiPetalDepositReceipt.json',s);self.assertIn('i<5',s)
  s=(R/'StudioHanamiSpringFloorScope.h').read_text()
  self.assertIn('HanamiPreview02PetalDepositUndercoat()&&Arm==1',s)
  s=(R/'StudioGroundNative.cpp').read_text()
  self.assertIn('!HanamiPetalDeposit::VerifyPrivate()',s);self.assertIn('PetalDepositSourceMatches(Material,true,false)',s)
  self.assertIn('PetalDepositSourceMatches(Current,false,Log)',s);self.assertIn('Witness.Bindings==(MeadowArm>=0?24:21)',s)
  s=(R/'StudioWorld.cpp').read_text()
  self.assertIn('Run.GroundLife.HanamiPetals.BeginUndercoat(*Soil,true)',s)
  self.assertIn('same_ground_contact_owner=1 native_accepted_seats_only=1',s)
  s=(R/'StudioHanamiPetalGroundNative.h').read_text();self.assertIn('DepositMask.IdleAt(Key+FIntPoint(X,Y))',s)
if __name__=='__main__':unittest.main()

from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
W=ROOT/'WildwoodStudio'
class LeafColor(unittest.TestCase):
 def test_private_closed(self):
  s=(W/'StudioHanamiLeafColorScope.h').read_text();h=(W/'StudioHanamiLeafColorPrivate.h').read_text()
  self.assertIn('Approved=false',h);self.assertIn('HanamiPreview02ArtOverhaul()&&FParse::Param',s);self.assertIn('!HanamiLeafColorPrivate::Approved',s);self.assertIn('ReceiptSHA1',s);self.assertIn('for(int32 I=0;I<3;++I)',s)
 def test_independent_masters_and_only_leaf_binding(self):
  scope=(W/'StudioHanamiSpringFloorScope.h').read_text();self.assertIn('HanamiLeafColor::PetalMaster:HanamiLeafColor::ArtMaster',scope)
  self.assertIn('return HanamiPetalDeposit::Master',scope);self.assertIn('return HanamiArtForestFloorMaster',scope)
  g=(W/'StudioGroundNative.cpp').read_text();self.assertIn('HanamiLeafColor::Requested()&&Source==TEXT("LeafBase")',g);self.assertIn('!HanamiLeafColor::VerifyPrivate()',g);self.assertIn('T->GetImportedSize()==FIntPoint(2048,2048)',g);self.assertIn('T->GetSizeX()==2048&&T->GetSizeY()==2048',g)
  self.assertIn('HanamiLeafColor::Requested()?HanamiLeafColor::PetalMaster:HanamiPetalDeposit::Master',g)
 def test_real_coverage_master(self):
  u=(ROOT/'UI/WayfinderStudioCoverageReview.cpp').read_text();self.assertIn('HanamiLeafColor::Requested()?(Undercoat?WildwoodStudio::HanamiLeafColor::PetalMaster:WildwoodStudio::HanamiLeafColor::ArtMaster)',u);self.assertIn('Deposit==1.f',u)
if __name__=='__main__':unittest.main()

import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
def read(name):return (W/name).read_text(encoding='utf8')
class Transformation(unittest.TestCase):
 def test_fixed_fixture_and_owner_unchanged(self):
  c=read('StudioHanamiPreview02Contract.h');n=read('StudioHanamiPreview02Native.cpp')
  self.assertIn('r.Requested==Composed&&r.ActualReviewed',c)
  self.assertIn('Lines[6]==TEXT("399")?Transformation:Lines[6]==TEXT("257")?TransformationControl:Off',n)
  self.assertIn('!bFixtureProfile||GroupMode!=(Requested==Transformation?',n)
 def test_exact_menu_fixture_only(self):
  n=read('StudioHanamiPreview02Native.cpp')
  self.assertIn('if(TransformationMenu)',n)
  self.assertIn('!bFixtureProfile||Requested!=Transformation||!GroupMode.IsEmpty()',n)
  self.assertIn('FParse::Value(Args,TEXT("StudioHanamiPreview02Survey="),Survey)',n)
  self.assertIn('!FParse::Param(Args,TEXT("WildwoodStudioReview"))||FParse::Param(Args,TEXT("WildwoodStudioCoverage"))',n)
  self.assertIn('Contains(TEXT("-TransformationMenu-"),ESearchCase::CaseSensitive)',n)
 def test_physical_recipe(self):
  w=read('StudioWorld.cpp');c=read('StudioHanamiPreview02Contract.h')
  self.assertIn('!Has(m,ForestHummocks)',c)
  self.assertIn('HanamiPreview02::UsesMeso(',w)
  self.assertIn('if(PreviewHummocks&&(!PreviewRelief||PhysicalMesoTrial||ForestHummockWitness))return false;',w)
  self.assertIn('if(ForestHummockWitness||PreviewHummocks)UE_LOG',w)
  self.assertIn('if(ForestHummockWitness){',w)
 def test_one_shared_budget_and_contact_owner(self):
  w=read('StudioWorld.cpp');g=read('StudioGroundLifeNative.h');p=read('StudioHanamiPetalGroundNative.h')
  self.assertIn('SelectFloorTurn(Now>=Run.NextTile',w)
  self.assertIn('Dense.Active&&Surface&&FloorTurn.Dense',w)
  self.assertIn('Run.GroundLife.Contact',w)
  self.assertIn('if(Structural&&AllowPetalWork)HanamiPetals.Tick',g)
  self.assertIn('HanamiPetals.Prune(Surface,Walker.GetActorLocation(),Contact)',g)
  self.assertIn('DenseCount>DenseMax||PetalCount>PetalMax',g)
  self.assertIn('HanamiPetals.Pending->Committed',g)
  self.assertIn('StudioHanamiPetalReceipt.json',p)
  self.assertNotIn('return;'+chr(92)+'n            if(Counts.Num()',p)
 def test_source_separate_complete_seats(self):
  n=read('ForestArtNative.cpp')
  self.assertIn('HanamiPreview02Has(HanamiPreview02::BloomPockets)',n)
  self.assertIn('CompleteBloomSeats',n)
  self.assertIn('CompleteDenseSeats',n)
if __name__=='__main__':unittest.main()

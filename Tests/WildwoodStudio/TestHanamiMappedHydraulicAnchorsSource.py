import unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Mapped(unittest.TestCase):
 def test_mapped_reference_never_old_coordinates(self):
  s=(W/'StudioWorld.cpp').read_text(encoding='utf8')
  self.assertIn('STUDIO_HANAMI_MAPPED_HYDRAULIC_REFERENCE',s)
  self.assertIn('const auto Arrival=Run.HanamiWalk.Approach',s)
  self.assertIn('Read(TEXT("BankReference"),FVector2D(Bank->P.X,Bank->P.Y),false)',s)
  self.assertIn('if(!Read(TEXT("BankReference"),FVector2D(32.,24.),false))return false;',s)
 def test_genuine_lake_and_outlet(self):
  p=(W/'HanamiMappedHydraulicAnchors.h').read_text(encoding='utf8')
  self.assertIn('wet.DepthM>.10&&std::abs(wet.WaterM-l.Stage)<=.05',p)
  s=(W/'StudioWorld.cpp').read_text(encoding='utf8')
  self.assertIn('MappedShore?TEXT("RosewaterLake"):TEXT("Sea")',s)
  self.assertIn('(!Q.Valid||Q.DepthM<=.10||Q.WaterM>=.05)',s)
  self.assertIn('if(!OutletConnected(l,sample))return {};',p)
  self.assertIn('q.WaterM>previous+.02',p)
  self.assertIn('const auto& p=l.OutletSill',p)
 def test_native_collision_contract_unchanged(self):
  s=(W/'StudioWorld.cpp').read_text(encoding='utf8')
  self.assertIn('if(HeightError>1.5)return false;',s)
  self.assertIn('Result.RegionFaces<10||Result.ContactWet<4',s)
  self.assertIn('Node.PondBasin==0&&Node.Pond&&Node.MeshPondStageM==Layout.Stage',s)
if __name__=='__main__':unittest.main()

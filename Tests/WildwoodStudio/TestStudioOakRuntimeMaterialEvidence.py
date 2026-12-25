import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class OakRuntimeEvidence(unittest.TestCase):
 def test_fail_closed_parent_material_and_graph(self):
  p=(R/'ForestArtNative.cpp').read_text(encoding='utf-8-sig');self.assertIn('!OakRuntimeMaterialPrivate::Approved',p);self.assertIn('UE_ARRAY_COUNT(OakRuntimeMaterialPrivate::GraphFiles)!=24',p);self.assertIn('Actual registered Oak runtime surface missing',p)
  h=(R/'StudioOakRuntimeMaterialPrivate.h').read_text(encoding='utf-8-sig');self.assertIn('Approved=false',h)
  e=(R/'StudioOakRuntimeMaterialEvidence.h').read_text(encoding='utf-8-sig');self.assertIn('HanamiMaterialEvidence::ReadRuntimeSurface(Material,Surface)',e);self.assertIn('Material->GetUsedTextures(Used)',e)
  for n in ('T_English_Oak_Bark_01_C','T_English_Oak_Bark_01_NAH','T_English_Oak_01_Foliage_CA','T_English_Oak_01_Foliage_NT'):self.assertIn(n,e)
 def test_actual_native_station_texture_proof(self):
  w=(R/'StudioWorld.cpp').read_text(encoding='utf-8-sig');self.assertIn('STUDIO_OAK_RUNTIME_TEXTURE station=',w);self.assertIn('C->GetMaterial(0),C->GetMaterial(1),OakTextures',w);self.assertIn('Tex->IsDefaultTexture()',w);self.assertIn('OakTextures.Num()!=4',w)
if __name__=='__main__':unittest.main()

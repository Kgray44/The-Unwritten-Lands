from pathlib import Path
import unittest
from HanamiWalkEvidence import RUNTIME_PARENT,runtime_yoshino_surface,runtime_petal_surface
ROOT=Path(__file__).resolve().parents[2]
class RuntimeSurface(unittest.TestCase):
 def test_actual_native_yoshino_slot_parent_and_effective_readback(self):
  row=dict(exact_slot_paths="1",migrated_runtime_parent_readback="1",bark_parent=RUNTIME_PARENT,foliage_parent=RUNTIME_PARENT,bark_blend="0",foliage_blend="0",bark_two_sided="0",foliage_two_sided="1",bark_shading_mask="2",foliage_shading_mask="8",bark_opacity_clip=".3333",foliage_opacity_clip=".3333")
  self.assertTrue(runtime_yoshino_surface(row))
  for key,value in (("bark_parent","/ProceduralVegetationEditor/fallback"),("foliage_blend","1"),("foliage_two_sided","0"),("migrated_runtime_parent_readback","0"),("bark_shading_mask","0")):
   self.assertFalse(runtime_yoshino_surface({**row,key:value}))
  with self.assertRaises(KeyError):runtime_yoshino_surface({"original_materials":"1"})
 def test_native_petal_runtime_surface_required(self):
  row=dict(two_sided="1",approved_source_geometry="1",exact_material_slot="1",migrated_runtime_parent_readback="1",material_parent=RUNTIME_PARENT,blend="1",shading_mask="8",opacity_clip=".3333")
  self.assertTrue(runtime_petal_surface(row))
  for key,value in (("material_parent","/Engine/DefaultMaterial"),("blend","0"),("two_sided","0"),("opacity_clip","nan"),("migrated_runtime_parent_readback","0")):
   self.assertFalse(runtime_petal_surface({**row,key:value}))
  with self.assertRaises(KeyError):runtime_petal_surface({"two_sided":"1","original_surface_approved":"1"})
 def test_cpp_actual_parent_and_instance_effective_properties_not_graph_claim(self):
  p=ROOT/'Source/UnwrittenLands/WildwoodStudio'; n=(p/'StudioHanamiMaterialEvidence.h').read_text();y=(p/'ForestArtNative.cpp').read_text().split('static bool AdmitYoshino(')[1].split('bool MeasureNativeCrowns')[0];g=(p/'StudioHanamiPetalGroundNative.h').read_text()
  for x in ('Cast<UMaterialInstance>(Material)','Instance->Parent.Get()','Parent->GetPathName()!=RuntimeParent','Material->GetMaterial()!=Parent','Material->GetShadingModels()','Material->GetOpacityMaskClipValue()','Material->GetBlendMode()','Material->IsTwoSided()'):self.assertIn(x,n)
  self.assertIn('migrated_runtime_parent_readback=1',y);self.assertIn('migrated_runtime_parent_readback=1',g)
  self.assertNotIn('original_materials=1',y);self.assertNotIn('original_surface_approved=1',g)
if __name__=='__main__':unittest.main()

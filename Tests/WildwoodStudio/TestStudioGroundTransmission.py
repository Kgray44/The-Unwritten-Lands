import ast,unittest
from pathlib import Path
p=Path(__file__).resolve().parents[2]/'Tools/Verdant/Studio/AuditStudioGroundTransmission.py'
s=p.read_text(encoding='utf-8-sig')
class Contract(unittest.TestCase):
 def test_read_only(self):
    tree=ast.parse(s)
    forbidden={'save_loaded_asset','set_editor_property','recompile_material','set_material_instance_parent','duplicate_asset','set_scalar_parameter_value'}
    calls={n.func.attr for n in ast.walk(tree) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute)}
    self.assertFalse(calls&forbidden)
 def test_independent_subsurface(self):
    self.assertIn('MP_SUBSURFACE_COLOR',s)
    self.assertIn('MP_MATERIAL_ATTRIBUTES',s)
    self.assertIn('attribute_set_types',s)
    self.assertIn('actual_reachable_transmission_expression',s)
    self.assertIn("'pixel_qualified':False",s)
 def test_source_and_manifest(self):
    self.assertIn('source_parameters_preserved',s)
    self.assertIn('selected_content_sha256',s)
    self.assertIn('for rel,row in ledger.items()',s)
if __name__=='__main__':unittest.main()

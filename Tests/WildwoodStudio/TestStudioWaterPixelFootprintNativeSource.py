import ast,unittest
from pathlib import Path
r=Path(__file__).resolve().parents[2]
class NativeAuthorContract(unittest.TestCase):
 def test_exact_duplicate_only(self):
  s=(r/'Content/Python/StudioWaterPixelFootprintNative.py').read_text();tree=ast.parse(s)
  calls={n.func.attr for n in ast.walk(tree) if isinstance(n,ast.Call) and isinstance(n.func,ast.Attribute)}
  self.assertFalse(calls&{'create_material_expression','connect_material_expressions','set_material_instance_parent','delete_asset','rename_asset'})
  self.assertIn('duplicate_asset(name,path,src)',s);self.assertIn("set_editor_property('code',patch(source_code(src)[1]))",s);self.assertIn('not graph_differences(g,q,True)',s);self.assertIn('not graph_differences(q,prior[\'derivative_graph\'],False)',s)
  self.assertIn("'native_render_accepted':False",s);self.assertIn('sha(file(V5_PACKAGE))==V5_ASSET_SHA',s)
if __name__=='__main__':unittest.main()

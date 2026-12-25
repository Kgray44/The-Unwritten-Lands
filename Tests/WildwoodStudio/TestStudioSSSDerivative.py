import ast,unittest
from pathlib import Path
P=Path(__file__).resolve().parents[2]/'Tools/Verdant/Studio/AuthorStudioSSSDerivative.py'
class Test(unittest.TestCase):
 def test_source(self):
  s=P.read_text(encoding='utf-8-sig');ast.parse(s)
  self.assertEqual(s.count('lib.connect_material_property('),1)
  self.assertIn('lib.connect_material_property(mul,\'\',P.MP_SUBSURFACE_COLOR)',s)
  self.assertIn(".65 if arm=='Positive' else 0.",s)
  self.assertIn('root_signature(m)==root_signature(q)',s)
  self.assertIn('effective_surface(original,lib)==effective_surface(derived,lib)',s)
  self.assertIn('base_snapshot(x)==base_snapshot(y)',s)
  self.assertIn('assert before==files',s)
  self.assertIn('assert out==expected',s)
  self.assertIn('return [[str(p),n.get_name() if n else None,o]',s)
  self.assertNotIn('set_editor_property(\'blend_mode\'',s)
  self.assertNotIn('set_editor_property(\'shading_model\'',s)
 def test_root_signature_json_roundtrip(self):
  import json
  tree=ast.parse(P.read_text(encoding='utf-8-sig'))
  fn=next(n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=='root_signature')
  node=type('MockNode',(),{'get_name':lambda self:'ExactNode'})()
  scope={'props':['Base','Missing'],'inputs':lambda mat,prop:(node,'RGB') if prop=='Base' else (None,None)}
  exec(compile(ast.Module(body=[fn],type_ignores=[]),str(P),'exec'),scope)
  actual=scope['root_signature'](None)
  self.assertEqual(actual,json.loads(json.dumps(actual)))
  bad=json.loads(json.dumps(actual));bad[0][1]='WrongNode';self.assertNotEqual(actual,bad)
if __name__=='__main__':unittest.main()

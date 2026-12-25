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
  self.assertIn('before==files and out==authored[\'controls\']',s)
  self.assertNotIn('set_editor_property(\'blend_mode\'',s)
  self.assertNotIn('set_editor_property(\'shading_model\'',s)
if __name__=='__main__':unittest.main()

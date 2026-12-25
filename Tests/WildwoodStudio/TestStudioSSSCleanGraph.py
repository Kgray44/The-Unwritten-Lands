import ast,unittest
from pathlib import Path
P=Path(__file__).resolve().parents[2]/'Tools/Verdant/Studio/AuthorStudioSSSCleanGraph.py'
class Test(unittest.TestCase):
 def test_source_contract(self):
  s=P.read_text();ast.parse(s)
  for v in ('expected={','assert sw==expected','source_silhouette_requires_render','source_pbr_equivalence_requires_render','COLOR'):self.assertIn(v,s)
  self.assertIn("custom(COLOR,[('Pigment',diffuse,'RGB')])",s)
  self.assertIn("prop(rough,'G',P.MP_ROUGHNESS)",s)
  self.assertIn("if role=='Fern':prop(diffuse,'A',P.MP_OPACITY_MASK)",s)
  self.assertIn("opacity_mask_clip_value',.5",s)
  self.assertIn("prop(custom(WIND,pins),'',P.MP_WORLD_POSITION_OFFSET)",s)
  self.assertIn('MATUSAGE_NANITE',s);self.assertIn('MATUSAGE_INSTANCED_STATIC_MESHES',s)
  self.assertIn("before['files']==files and before['controls']==out",s)
  self.assertNotIn('duplicate_asset',s)
 def test_positive_negative_same_pigment(self):
  s=P.read_text();self.assertEqual(s.count('link(pigment'),1)
  self.assertIn("r=.65 if arm=='Positive' else 0.",s)
  self.assertIn('source_pigment_code_unchanged',s)
if __name__=='__main__':unittest.main()

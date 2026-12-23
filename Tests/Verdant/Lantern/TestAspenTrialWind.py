import unittest
from AspenTrialWind import names,route
class AspenTrialWind(unittest.TestCase):
 def test_exact_distinct_native_skeletal_sources(self):
  self.assertEqual(len(set(names())),8)
  cmds=route().split(",");self.assertEqual(sum(x.endswith(":Shot") for x in cmds),48)
  for n in names():self.assertEqual(sum(x.endswith("LanternWindSpecies_"+n) for x in cmds),1)
  frames=[int(c.split(":")[0]) for c in cmds];self.assertEqual(frames,sorted(set(frames)))
 def test_packaged_source_identity(self):
  from Compare import aspen_draws
  def line(form,v):
   n=f"Tree_European_Aspen_01_{v}"
   return f"LANTERN_DRAW form={form} mesh=/Game/Megaplant_Library/Tree_European_Aspen/Tree_European_Aspen_01/{n}.{n} count=12"
  rows=[line(200,"A"),line(202,"B"),line(300,"C"),line(201,"D")]
  self.assertEqual(sum(aspen_draws("\n".join(rows))[0].values()),48)
  giant="Tree_Norway_Spruce_01_A";path=f"/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/{giant}.{giant}"
  specimen=f"LANTERN_DRAW form=200 mesh={path} count=3"
  proved=f"LANTERN_ASPEN_GIANT_FALLBACK form=200 mesh={path} count=3 reason=authored_aspen_too_short"
  self.assertEqual(sum(aspen_draws("\n".join(rows+[specimen,proved]))[1].values()),3)
  with self.assertRaises(AssertionError):aspen_draws("\n".join(rows+[specimen]))
  for bad in (rows[:-1],rows[:3]+[line(201,"A")],rows[:3]+[rows[-1].replace("Tree_European_Aspen","Tree_Norway_Spruce")]):
   with self.assertRaises(AssertionError):aspen_draws("\n".join(bad))
 def test_actual_protected_native_data_missing_or_empty_rejected(self):
  from AspenTrialWind import native_data
  good="LANTERN_WIND_NATIVE_DATA asset=Tree groups=3 group_bones=12 chains=4 authored_structure=0 ref_bones=13 enabled=1"
  self.assertEqual(native_data(good,[("Tree",)])[0]["chains"],4)
  for bad in ("",good.replace("group_bones=12","group_bones=0"),good.replace("asset=Tree","asset=Wrong")):
   with self.assertRaises(AssertionError):native_data(bad,[("Tree",)])
if __name__=="__main__":unittest.main()

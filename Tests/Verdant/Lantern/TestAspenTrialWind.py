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
  self.assertEqual(sum(aspen_draws("\n".join(rows)).values()),48)
  for bad in (rows[:-1],rows[:3]+[line(201,"A")],rows[:3]+[rows[-1].replace("Tree_European_Aspen","Tree_Norway_Spruce")]):
   with self.assertRaises(AssertionError):aspen_draws("\n".join(bad))
if __name__=="__main__":unittest.main()

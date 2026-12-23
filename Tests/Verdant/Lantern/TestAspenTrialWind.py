import unittest
from AspenTrialWind import names,route
class AspenTrialWind(unittest.TestCase):
 def test_exact_distinct_native_skeletal_sources(self):
  self.assertEqual(len(set(names())),8)
  cmds=route().split(",");self.assertEqual(sum(x.endswith(":Shot") for x in cmds),48)
  for n in names():self.assertEqual(sum(x.endswith("LanternWindSpecies_"+n) for x in cmds),1)
  frames=[int(c.split(":")[0]) for c in cmds];self.assertEqual(frames,sorted(set(frames)))
if __name__=="__main__":unittest.main()

import unittest
from BermudaFeatheredClumps import SPECS,choose,taper
class FeatheredSource(unittest.TestCase):
 def test_deterministic_native_root_selection(self):
  roots={i:((i%25-12)*.014,(i//25-12)*.014) for i in range(625)}
  sets=[]
  for spec in SPECS:
   a=choose(spec,roots);self.assertEqual(a,choose(spec,roots));self.assertGreater(len(a),0)
   self.assertEqual(len(a),len(set(a)));self.assertTrue(all(i in roots for i in a))
   self.assertEqual(taper(spec,spec[1:3])[1],1.)
   self.assertEqual(taper(spec,(3.,3.))[1],0.)
   sets.append(tuple(a))
  self.assertEqual(len(set(sets)),len(SPECS))
  self.assertGreater(max(map(len,sets)),3*min(map(len,sets)))
 def test_no_rectangular_root_clip(self):
  roots={i:((i%41-20)*.0125,(i//41-20)*.0125) for i in range(1681)}
  for spec in SPECS:
   self.assertTrue(all(max(map(abs,roots[i]))<.245 for i in choose(spec,roots)))
if __name__=="__main__":unittest.main()

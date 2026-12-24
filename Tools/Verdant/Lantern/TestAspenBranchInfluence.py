import unittest
from AspenBranchInfluence import proposed,consistent
class BranchTrial(unittest.TestCase):
 def test_fixed_trunk_and_progressive_tips(self):
  group=dict(use_dual_influence="False",influence="0.6",min_influence="0.0",max_influence="0.0",shift_top="0.0",is_trunk_group="True")
  before=[group,dict(group,is_trunk_group="False"),dict(group,is_trunk_group="False")]
  after=proposed(before)
  self.assertEqual(after[0],before[0]);self.assertTrue(consistent(before,after))
  self.assertEqual(after[1]["min_influence"],"0.72");self.assertEqual(after[1]["max_influence"],"0.98")
  after[0]["influence"]="1.0"
  with self.assertRaises(AssertionError):consistent(before,after)
if __name__=="__main__":unittest.main()

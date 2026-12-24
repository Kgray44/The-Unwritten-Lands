"""Explicit diagnostic roster must never accept rigid mature trees or silently lose sites."""
import unittest
from AspenTrialWind import qualified_mature_draws, qualified_names
class TestQualifiedRoster(unittest.TestCase):
    def test_exact_names(self):
        self.assertEqual(qualified_names(),["Tree_European_Aspen_01_D"]+[f"Tree_Norway_Spruce_01_{v}" for v in "ABCD"])
    def test_native_draws(self):
        rows="\n".join(f"LANTERN_DRAW form=202 mesh=/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_{v}.Tree_Norway_Spruce_01_{v} count={n}" for v,n in zip("ABC",(3000,3000,2922)))
        self.assertEqual(qualified_mature_draws(rows),8922)
        for bad in (rows.replace("2922","2921"),rows.replace("Spruce_01_C","Spruce_01_D"),rows.replace("Norway_Spruce","European_Aspen"),rows.replace("form=202","form=0")):
            with self.assertRaises(AssertionError): qualified_mature_draws(bad)
if __name__=="__main__":unittest.main()

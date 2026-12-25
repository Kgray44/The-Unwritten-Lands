from pathlib import Path
import unittest
B=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class Contract(unittest.TestCase):
 def test_private_initial_same_stock(self):
  s=(B/'WildwoodStudio/HanamiInitialDecorativePatch.h').read_text();self.assertIn('InitialOwnerNotYetCommitted',s);self.assertIn('ClaimExactCarpet(crown.Tree',s);self.assertIn('InitialReserveId(crown.Tree',s);self.assertIn('ExistingOrDisturbedIds',s);self.assertIn('TileVisualCap',s)
  a=(B/'Verdant/Zephyr/HanamiGroundDeposit.h').read_text();self.assertIn('0x48414e414d49ull+I',a);self.assertIn('0x48414e414d49ull+ordinal',s)
 def test_distinct_clover_and_actual_carpet_support(self):
  s=(B/'WildwoodStudio/HanamiInitialDecorativePatch.h').read_text();self.assertIn('a.Carpet(2)',s);self.assertIn('a.Rooted(3)',s);self.assertIn('ActualTerrainSupport',s);self.assertIn('ActualCanonicalClearance',s);self.assertIn('AllActualRootSupports',s);self.assertIn('h.Light>.64',s);self.assertIn('initial-stock owner only',s)
if __name__=='__main__':unittest.main()

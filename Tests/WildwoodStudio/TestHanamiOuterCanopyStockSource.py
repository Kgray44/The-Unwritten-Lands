from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Outer(unittest.TestCase):
 def test_same_owner_residual_stock(self):
  s=(R/"HanamiOuterCanopyStock.h").read_text()
  for q in ("PrimaryRadius=14","MaxOuterTiles=48","MaxOuterInstances=220","MaxOuterMature=144","OuterEndCullM-16.","!C.CompletePlan||!C.ExactNativeSources||!C.MeasuredFallback","ExistingDigest!=PlannedDigest","Change::RetainPrimary","Remaining.FallbackTriangles"):self.assertIn(q,s)
  self.assertNotIn("Camera",s)
  self.assertNotIn("BuildTile(",s)
if __name__=="__main__":unittest.main()

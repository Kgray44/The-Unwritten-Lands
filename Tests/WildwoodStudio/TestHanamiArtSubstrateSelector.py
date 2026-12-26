from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp"
class ArtSubstrateSelector(unittest.TestCase):
 def test_exact_native_art_master_and_scalar(self):
  s=R.read_text(encoding="utf8");h=s[s.index("static FORCENOINLINE bool StudioCoverageSubstrateMaterialMatches"):s.index("// The real mixed-walk")]
  for x in ("HanamiPreview02ArtOverhaul()","M_HanamiArtForestFloor.M_HanamiArtForestFloor","StudioArtForestFloorActive","ExactPath&&Scalar&&Active==1.f","!MossOnly&&Path","M_HanamiRockMossFinish.M_HanamiRockMossFinish"):
   self.assertIn(x,h)
  self.assertEqual(s.count("StudioCoverageSubstrateMaterialMatches(M,false)"),2)
  self.assertEqual(s.count("StudioCoverageSubstrateMaterialMatches(M,true)"),1)
  self.assertEqual(s.count("StudioCoverageSubstrateMaterialMatches(RoleMID,true)"),1)
 def test_no_dry_pose_or_scalar_bypass(self):
  s=R.read_text(encoding="utf8")
  self.assertIn("DrySeat=Grounded()&&Env.bValid&&!Env.Water.Valid",s)
  self.assertIn("!MID||!Camera||!DrySeat||!ModeRead||Mode!=0.f",s)
  self.assertIn("ambiguous wide substrate material",s)
  self.assertIn("role witness exact prior scalar refused",s)
  self.assertIn("close moss actual pose/material/dry seat drift",s)
if __name__=="__main__":unittest.main()

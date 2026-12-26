import unittest
from pathlib import Path
class WideSubstrateRaw(unittest.TestCase):
 def test_existing_wide_same_pose_only(self):
  s=(Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();a=s[s.index('        // Explicit rich raw fixture only:'):s.index('        if(TerrainRawScope&&Region==4)')];b=s[s.index('    case 275:'):s.index('    case 260:',s.index('    case 275:'))]
  for x in ('TerrainRoleScope&&TerrainRawScope','Region==1||Region==2','StudioHanamiPreview02RichMapComposite','Env.Water.Valid','ReviewIndex=275'):self.assertIn(x,a)
  for x in ('Expected=ReviewIndex-275','ViewOrigin.ContainsNaN','STUDIO_HANAMI_SUBSTRATE_WIDE_PROJECTION_ROW','Readback.Eye,TerrainRawEye','Mode!=float(Expected)','mode1_soil_litter_leaf=1 mode2_needle_rock_moss=1','SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f)','ReviewIndex=3','SubstrateWide%sMode%d'):self.assertIn(x,b)
  self.assertNotIn('TeleportTo',a+b)
if __name__=='__main__':unittest.main()

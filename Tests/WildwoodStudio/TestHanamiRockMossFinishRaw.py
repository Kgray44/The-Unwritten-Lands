import unittest
from pathlib import Path
class MossFinishRaw(unittest.TestCase):
 def test_debug_is_separate_same_pose_and_restored(self):
  s=(Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  a=s[s.index('    case 271:'):s.index('    case 272:')]; b=s[s.index('    case 272:'):s.index('    case 273:',s.index('    case 272:'))]
  self.assertIn('debug_mode=5 restored=1',a);self.assertIn('StudioHanamiPreview02RockMossFinish=',a);self.assertIn('StudioRockMossFinishActive',a);self.assertIn('ReviewIndex=272',a);self.assertIn('Mode!=6.f',b);self.assertIn('StudioRockMossFinishActive',b);self.assertIn('GFrameCounter<TerrainRoleSetFrame+4',b);self.assertIn('0x48545203u',b);self.assertIn('OfftrailMossFinishC.bin',b);self.assertIn('OfftrailMossFinishDepthR32.bin',b);self.assertIn('r_rock=1 g_rock_times_finish=1 b_finish=1 debug_mode=6 restored=1',b);self.assertIn('SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f)',b);self.assertIn('FVector::Dist(Readback.Eye,TerrainRawEye)>.25',b)
 def test_close_ground_existing_route_only(self):
  s=(Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();a=s[s.index('    case 273:'):s.index('    case 260:',s.index('    case 273:'))]
  for x in ('Region!=0&&Region!=1&&Region!=4','ExplorerCrouch::Lowered(Walker)','Env.Water.Valid','0x48545205u','MossClose%s%s','StudioRockMossFinishActive','GFrameCounter<TerrainRoleSetFrame+4','Readback.Eye,TerrainRawEye','STUDIO_HANAMI_TERRAIN_MOSS_CLOSE','ReviewIndex=5','SetScalarParameterValue(TEXT("StudioWeightDebug"),0.f)'): self.assertIn(x,a)
if __name__=='__main__':unittest.main()

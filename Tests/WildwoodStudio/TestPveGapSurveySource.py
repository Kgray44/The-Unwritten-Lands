from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class NarrowGapSurveyContract(unittest.TestCase):
 def test_scope(self):
  src=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text();self.assertIn('WayfinderTest-Studio-Coverage-PveGapSurvey-',src);self.assertIn('if(PveGapSurveyRequested())return false;',src)
  scope=src.split('inline bool PveGapSurveyCommandScope()')[1].split('inline bool ProjectEnabled')[0]
  for f in ('StudioDuffHabitatOpticsWitness','StudioWaveActionPreview','StudioPveMidstoryPilot','StudioBermudaMediumSward'):self.assertIn(f,scope)
 def test_actual_halo_nonadmission(self):
  src=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text().split('bool SurveyPveGap(')[1].split('bool AIsland::StudioCoverageArtWitness(')[0]
  for token in ('GetInstanceId(I)','GetInstanceTransform','IsRegistered','Tile.Components','Digest!=Tile.IdDigest','Plan.Items.size()!=Tile.Instances','Hit.GetComponent()!=&Terrain','OverlapBlockingTestByChannel','route_clearance_proven=0','collision_qualified=0','placement=0','Checked==25'):self.assertIn(token,src)
  for token in ('NewObject<','RegisterComponent','Admit(','AddInstance','LoadObject','SeatedItems'):self.assertNotIn(token,src)
 def test_existing_dispatch(self):
  src=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text();self.assertIn('StudioCoverageArtWitness(SurveyPoint',src);self.assertNotIn('StudioPveGapSurvey(',src)
if __name__=='__main__':unittest.main()

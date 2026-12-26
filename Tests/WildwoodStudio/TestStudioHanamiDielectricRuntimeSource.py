from pathlib import Path
import unittest
class DielectricRuntime(unittest.TestCase):
 def test_strict_separate_candidate(self):
  root=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
  water=(root/'StudioHanamiArtWater.h').read_text(); world=(root/'StudioWorld.cpp').read_text()
  for x in ('Enabled=false','StudioHanamiPreview02DielectricWater','!Enabled','RenderOffscreen','-DielectricWater-','AssetSha1,78164','StudioHanamiWaterDielectricAuthorFresh.json','StudioHanamiWaterDielectricAdditiveTransfer.json','!DielectricRequested()||ExactDielectric()','GetPathName()!=MaterialPath()','STUDIO_HANAMI_DIELECTRIC_WATER','exact_v6_wave=1','local_grid_valid=0 action_atlas=0','actual_gust_cue=0','else if(Log){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_ART_WATER'):
   self.assertIn(x,water)
  for x in ('DielectricRequested()&&!ArtWater)return false','ArtWater?WildwoodStudio::HanamiArtWater::MaterialPath()','ArtWaterRead?WildwoodStudio::HanamiArtWater::MaterialPath()','HanamiArtWater::ExactSource()','HanamiArtWater::Read(*StreamWater,true','HanamiArtWater::Read(*StreamWater,false'):
   self.assertIn(x,world)
if __name__=='__main__':unittest.main()

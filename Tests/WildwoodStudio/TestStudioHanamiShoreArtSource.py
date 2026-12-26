import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Shore(unittest.TestCase):
 def test_owned_gravel_bank_only_and_physical_gates(self):
  p=(R/'StudioRiverDryPopulation.h').read_text()
  for x in ('ShoreTileCap=6,ShoreResidentTileCap=25','shoreArt?8u:4u','G.Wet||G.Channel||G.DepthM>.001||G.DrainageM<=.35','Z.Valid&&Z.Wet&&Z.DepthM>=.10','if(Nearest>6.)continue','if(Cluster<.16)continue','SeatOpenGravel','if(Crest>.10)'):self.assertIn(x,p)
  self.assertIn('const unsigned ShoreCandidateGridSide=shoreArt?8u:4u',p)
  self.assertNotIn('const unsigned Side=',p)
  n=(R/'StudioRiverDryNative.cpp').read_text()
  for x in ('ShoreArt=WildwoodStudio::HanamiPreview02ArtOverhaul()','!RiverRockApproval::Enabled','ExactOpenColumns','P.FormId>3','GetCollisionEnabled()!=ECollisionEnabled::NoCollision','Ground.Wet||Ground.Channel||Ground.DepthM>.001','Difference< -.03000001||Difference>.10000001','Visible*2<Interior','water_geometry_changed=0','STUDIO_HANAMI_SHORE_ART_TILE'):self.assertIn(x,n)
  f=(R/'ForestArtNative.cpp').read_text()
  self.assertIn('SeatWitness&&(WildwoodStudio::RiverRockDryCommandScope()||WildwoodStudio::HanamiPreview02ArtOverhaul())',f)
 def test_art_v6_no_grid_and_physical_absorption(self):
  w=(R/'StudioWorld.cpp').read_text()
  self.assertIn('const bool ArtWater=WildwoodStudio::HanamiPreview02ArtOverhaul()',w)
  self.assertIn('ArtWater&&(WaterOpticsV1Trial||WaterOpticsV2Trial||WaterOpticsV3Trial||WaterLocalAirTrial||WaterWaveActionGpuTrial||!WildwoodStudio::HanamiArtWater::ExactSource())',w)
  self.assertIn('ArtWaterRead?WildwoodStudio::HanamiArtWater::Path:',w)
  self.assertIn('WindRead.Equals(FLinearColor(OwnerWind.X,OwnerWind.Y,0.f),.005f)',w)
  h=(R/'StudioHanamiArtWater.h').read_text()
  for x in ('Bytes.Num()!=77983','6DB336445B94D4179735BD571813E52ACE5ADE4C','GridValid!=0.f','FreshwaterSpectral::Arm::Low','Color(Reference.ScatteringPerCm)','SetVectorParameterValue(TEXT("AbsorbPerCm")','actual_chemistry=0 actual_gust_cue=0'):self.assertIn(x,h)
if __name__=='__main__':unittest.main()

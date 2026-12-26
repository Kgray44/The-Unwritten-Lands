import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Shore(unittest.TestCase):
 def test_owned_gravel_bank_only_and_physical_gates(self):
  p=(R/'StudioRiverDryPopulation.h').read_text()
  for x in ('ShoreTileCap=6,ShoreResidentTileCap=25','shoreArt?8u:4u','G.Wet||G.Channel||G.DepthM>.001||G.DrainageM<=.35','Z.Valid&&Z.Wet&&Z.DepthM>=.10','if(Nearest>6.)continue','if(Cluster<.16)continue','SeatOpenGravel','if(Crest>.10)'):self.assertIn(x,p)
  n=(R/'StudioRiverDryNative.cpp').read_text()
  for x in ('ShoreArt=WildwoodStudio::HanamiPreview02ArtOverhaul()','!RiverRockApproval::Enabled','ExactOpenColumns','P.FormId>3','GetCollisionEnabled()!=ECollisionEnabled::NoCollision','Ground.Wet||Ground.Channel||Ground.DepthM>.001','Difference< -.03000001||Difference>.10000001','Visible*2<Interior','water_geometry_changed=0','STUDIO_HANAMI_SHORE_ART_TILE'):self.assertIn(x,n)
  f=(R/'ForestArtNative.cpp').read_text()
  self.assertIn('SeatWitness&&(WildwoodStudio::RiverRockDryCommandScope()||WildwoodStudio::HanamiPreview02ArtOverhaul())',f)
if __name__=='__main__':unittest.main()

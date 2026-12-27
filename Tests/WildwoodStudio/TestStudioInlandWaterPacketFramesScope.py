from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class PacketFramesScope(unittest.TestCase):
 def test_pair_scope(self):
  c=(R/"StudioHanamiPreview02Native.cpp").read_text()
  for key in ("ArtCarpetBankApron-WaterRef-r01","ArtCarpetBankApron-WaterPacket-r01","ART_CARPET_BANK_APRON_WATER_REF_V1","ART_CARPET_BANK_APRON_WATER_PACKET_V1","PacketNamed&&HasValue","SurfaceRiparianBits!=31u","Seen.Contains(TEXT(\"studiohanamiwaterpacketframes\"))!=PacketNamed","STUDIO_HANAMI_PACKET_FRAMES_ADMISSION"):
   self.assertIn(key,c)
 def test_material_exact_default_and_dependency(self):
  h=(R/"StudioHanamiArtWater.h").read_text()
  for key in ("HanamiPreview02WaterPacketFramesArm()==2?PacketFramesPath:DielectricRequested()?DielectricPath:Path","HanamiPreview02WaterPacketFramesArm()==0||ExactPacketFrames()","!DielectricRequested()||!LocalWaterRequested()||!FreshwaterScatteringRequested()","AssetSha1,79207","StudioHanamiWaterPacketFramesAuthorFresh.json","StudioHanamiWaterPacketFramesAdditiveTransfer.json","STUDIO_HANAMI_PACKET_FRAMES_BIND","optical_acceptance=0"):
   self.assertIn(key,h)
if __name__=="__main__":unittest.main()

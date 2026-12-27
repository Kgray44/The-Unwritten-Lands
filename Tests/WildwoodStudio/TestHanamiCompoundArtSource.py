from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestCompoundArt(unittest.TestCase):
 def test_exact_names_and_flags(self):
  c=(R/"StudioHanamiPreview02Native.cpp").read_text()
  for s in ("ArtCarpetBankApronCompound-r01","ArtCarpetBankApronCompoundWaterRef-r01","ArtCarpetBankApronCompoundWaterPacket-r01","ART_CARPET_BANK_APRON_COMPOUND_V1","ART_CARPET_BANK_APRON_COMPOUND_WATER_REF_V1","ART_CARPET_BANK_APRON_COMPOUND_WATER_PACKET_V1","compound_manifest_exact_feature_bits","HanamiCompoundArt::Encode(SurfaceRiparianBits,AggregateSelected,ShelfSelected","STUDIO_HANAMI_COMPOUND_ART_ADMISSION","Lines[8]!=FString::FromInt(int32(CompoundBits))"):
   self.assertIn(s,c)
  for scope in ("Required","Optional","FixtureOnly","SurfaceRiparianOptional","Valued","ExactBase"):
   seg=c.split("const TArray<FString> "+scope+"={",1)[1].split("};",1)[0].lower()
   for flag in ("studiohanamipetalaggregatesurface","studiohanamis07bankshelf","studiohanamiwidelowgrass","studiohanamiwaterpacketframes"):self.assertNotIn(flag,seg)
 def test_prior_exact_isolated_names(self):
  c=(R/"StudioHanamiPreview02Native.cpp").read_text()
  for s in ("ART_CARPET_BANK_APRON_V1","ART_CARPET_BANK_APRON_AGGREGATE_V1","ART_CARPET_BANK_APRON_SHELF_V1","ART_CARPET_BANK_APRON_WATER_REF_V1","ART_CARPET_BANK_APRON_WATER_PACKET_V1","ART_CARPET_BANK_APRON_WIDE_LOW_V1","ART_CARPET_BANK_APRON_WIDE_LOW_WATER_REF_V1","ART_CARPET_BANK_APRON_WIDE_LOW_WATER_PACKET_V1","surface_riparian_exact_disposable_runtime_only","packet_frames_exact_fixture_arm_and_bits"):
   self.assertIn(s,c)
 def test_native_owners_fail_closed(self):
  a=(R/"StudioHanamiPetalAggregateNative.h").read_text();s=(R/"StudioBankShelfNative.cpp").read_text();w=(R/"StudioHanamiArtWater.h").read_text();g=(R/"VendorGrassWideLowSources.h").read_text()
  self.assertIn("!HanamiPetalAggregatePrivate::Approved",a);self.assertIn("StudioHanamiPetalAggregateLattice.bin",a)
  self.assertIn("!A::Approved",s);self.assertIn("StudioS07ShelfGeometry.bin",s)
  self.assertIn("ExactPacketFrames()",w);self.assertIn("StudioHanamiWaterPacketFramesAdditiveTransfer.json",w)
  self.assertIn("Enabled=false,NativeWindOpticalQualified=false",g)
if __name__=="__main__":unittest.main()

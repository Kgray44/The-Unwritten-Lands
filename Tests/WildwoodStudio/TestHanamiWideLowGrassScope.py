from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class TestWideLow(unittest.TestCase):
 def test_closed_profile_and_default(self):
  c=(R/"StudioHanamiPreview02Native.cpp").read_text();h=(R/"VendorGrassWideLowSources.h").read_text()
  for k in ("ArtCarpetBankApron-WideLow-r01","ArtCarpetBankApron-WideLowWaterRef-r01","ArtCarpetBankApron-WideLowWaterPacket-r01","ART_CARPET_BANK_APRON_WIDE_LOW_V1","ART_CARPET_BANK_APRON_WIDE_LOW_WATER_REF_V1","ART_CARPET_BANK_APRON_WIDE_LOW_WATER_PACKET_V1","wide_low_exact_fixture_and_bits","StudioHanamiWideLowGrass","owner=0 release=0"):
   self.assertIn(k,c)
  self.assertIn("Enabled=false,NativeWindOpticalQualified=false",h)
 def test_real_material_root_habitat_and_actual_receipts(self):
  n=(R/"StudioWildGrassNative.cpp").read_text()
  for k in ("NativeWindOpticalQualified","SealCount!=18","StudioVendorGrassWideLowTrialReceipt.json","ReadConnectedLowEmergence(*Art,Src)","WideLowSourceGain(Src,Ref)","Src.Data.Habitat=Ref.Data.Habitat","Src.Data.Use=Ref.Data.Use","Art->GetMaterial(0)!=Original","STUDIO_HANAMI_WIDE_LOW_STATION","STUDIO_HANAMI_WIDE_LOW_TILE","source_sum_not_union=1"):
   self.assertIn(k,n)
 def test_budget_and_world_stable_selection(self):
  p=(R/"HanamiWildGrassPlan.h").read_text()
  for k in ("bool WideLow=false","WideLow?Sources.size()!=12","WideLowSourceGain(Sources[10],Sources[6])","WideLowSourceGain(Sources[11],Sources[8])","Candidate.Data.ProjectedUnionM2>=1.15*Cost*Control.Data.ProjectedUnionM2","(WideLow||(TallOpenStock&&HighArea))","!WideLow&&LowSward","if(WideLow&&!Spend","RootClear(X,Y,.004)","Low>High","Across.Clears(Roots)"):
   self.assertIn(k,p)
  self.assertIn("MaxUnits=1280,MaxRoots=32000,MaxFallback=1200000,MaxSource=12000000",p)
if __name__=="__main__":unittest.main()

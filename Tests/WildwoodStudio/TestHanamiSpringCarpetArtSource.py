from pathlib import Path
import unittest
class SpringCarpetArtSource(unittest.TestCase):
 def test_scope_budget_and_actual_terrain_support(self):
  root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
  f=(root/"ForestArt.h").read_text(encoding="utf-8");p=(root/"HanamiSpringCarpetPlan.h").read_text(encoding="utf-8");n=(root/"StudioHanamiSpringCarpetNative.h").read_text(encoding="utf-8");g=(root/"StudioHanamiPetalGroundNative.h").read_text(encoding="utf-8");l=(root/"StudioGroundLifeNative.h").read_text(encoding="utf-8")
  for s in ("ArtFernPolicy","H.Moisture>=.76","H.DrainageDistanceM<=3.5","<.08","AppendHabitatGuildRecovery(plan,seed,sample,ArtClear","AppendLushGuild(plan,seed,sample,ArtClear"):self.assertIn(s,f)
  for s in ("GroupCap=320","TriangleCap=1200000","LooseCap=3072","RadiusX=1.45","RadiusY=.95","NativeTriangles{{4144,3472,3248}}","SourcePetals{{37,31,29}}","(LooseCap+GroupCap)*ResidentCap+288*25<=44064","Bloom::Dry(h)","cover.Hidden(X,Y)"):self.assertIn(s,p)
  for s in ("StudioHanamiThe8FloorReceipt.json","S->Scale!=.48","Src->SupportCount","Gap>Src->GapCm||Bury>Src->BuryCm","OverlapBlockingTestByChannel","W.Supports!=W.Components","actual_source_components","biological_stock=0","GetInstanceTransform(j,Actual,false)"):self.assertIn(s,n)
  self.assertIn("HanamiPreview02ArtOverhaul()",g);self.assertIn("carpet?SpringCarpet::LooseCap:Bloom::TileCap",g);self.assertIn("Carpet.Retire(Key)",g);self.assertIn("Carpet.End()",g)
  self.assertIn("DenseCount+PetalCount+CarpetCount",l)
if __name__=="__main__":unittest.main()

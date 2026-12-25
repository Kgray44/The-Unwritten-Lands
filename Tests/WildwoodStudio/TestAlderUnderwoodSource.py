from pathlib import Path
import unittest
from ArtEvidence import source,inspect_art,ALDER_MATERIAL
from TestArtEvidence import CROWNS,TREE
P=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class AlderUnderwoodSource(unittest.TestCase):
 def test_exact_actual_source_and_wind(self):
  s=(P/"ForestArtNative.cpp").read_text(encoding="utf8")
  h=(P/"ForestArt.h").read_text(encoding="utf8")
  for t in ("SM_BlackAlder_Sapling_01","SM_BlackAlder_Sapling_05","SM_BlackAlder_Seedling_01","MI_BlackAlder_Sapling_TwoSided","MPC_GlobalFoliageActor","BindStaticSourceMaterials(Batch)","StaticSourceMaterialsMatch(Batch)","SetEvaluateWorldPositionOffset(Alive||Alder)","P.Variant>=2","P.Variant!=2","STUDIO_ALDER_BATCH"):
   self.assertIn(t,s)
  for t in ("SM_BlackAlder_Sapling_04","SM_BlackAlder_Seedling_02","SM_BlackAlder_Forest_04","SetActorRotation"):
   self.assertNotIn(t,s)
  self.assertIn("metrics->Scan(Role::AlderYoung,variant)",h)
  self.assertIn("p.Interaction=Contact::None",h)
  self.assertIn("AlderNativeScale",h)
 def test_receipt_is_not_faked_by_counts(self):
  dims="".join(f"STUDIO_ALDER_SOURCE role=13 variant={i} source={source(13,i)}.{source(13,i).rsplit('/',1)[-1]} width_m=1.0 depth_m=1.1 height_m=1.0\n" for i in range(3))
  def batch(i,n,contact):
   return f"STUDIO_ALDER_BATCH variant={i} source={source(13,i)} material={ALDER_MATERIAL} wpo=1 actual_native_scale=1 count={n}\nSTUDIO_ART_BATCH tile=-1,2 role=13 variant={i} source={source(13,i)} count={n} interaction={contact}\n"
  b=batch(0,2,2)+batch(2,3,0)
  tile="STUDIO_ART_TILE tile=-1,2 instances=5 assemblies=1 tree_collision=2 physical_scans=0 fallback_scan_collision=0 rooted=0 pose=ef12 ids=4567 max_seat_delta_cm=0.200\nSTUDIO_ART tile=-1,2 canopy=0 placements=5 assemblies=1\n"
  good=CROWNS+dims+TREE+b+tile
  self.assertEqual(inspect_art(good)["unique_roles"]["AlderYoung"],5)
  for bad in (good.replace("wpo=1","wpo=0"),good.replace("interaction=0","interaction=2"),good.replace(ALDER_MATERIAL,"/Game/Fake"),CROWNS+TREE+b+tile,good.replace("actual_native_scale=1","actual_native_scale=0")):
   with self.assertRaises(ValueError):inspect_art(bad)
if __name__=="__main__":unittest.main()

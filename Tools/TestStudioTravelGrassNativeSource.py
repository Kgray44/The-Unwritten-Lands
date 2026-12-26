from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands/WildwoodStudio'
C=(R/'StudioTravelGrassNative.cpp').read_text();P=(R/'HanamiTravelGrassPlan.h').read_text();N=(R/'ForestArtNative.cpp').read_text()
class TravelGrassSource(unittest.TestCase):
 def test_pure_source(self):
  for token in ('AppendHanamiBroadField','H::Build','Canonical.HanamiFieldRoots','std::equal(Canonical.Items','false,true','P.HorizonRoot=true'):
   self.assertIn(token,P)
 def test_native_existing_scope_and_owner(self):
  for token in ('ExactScope()','StudioHanamiPreview02TravelGrassStock','!ActualNearIds.Contains(Id)','ActualNearIds.Contains(P.Id)','Lease.PlanDigest!=Digest(Supplement)','BuildTile(Owner,Root,Supplement','Base.TravelGrassSupplement=MoveTemp(NewTile)','RetireTile(Owner,Child)','GetInstanceTransform','Terrain.LineTraceComponent','Residual>1.5','canonical_unchanged=1'):
   self.assertIn(token,C)
  self.assertIn('RetireTile(Owner,*Tile.TravelGrassSupplement)',N)
  self.assertNotIn('StudioTravelGrassNative.h',(R/'StudioWorld.cpp').read_text())
 def test_no_other_asset_owner(self):
  self.assertNotIn('NewObject<',C)
  self.assertNotIn('LoadObject<',C)
  self.assertNotIn('SpawnActor<',C)
if __name__=='__main__':unittest.main()

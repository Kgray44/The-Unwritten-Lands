"""Static source contracts only; no engine or physical result simulated."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
S=ROOT/'Source/UnwrittenLands/WildwoodStudio'
class ShelfSource(unittest.TestCase):
 def setUp(self):
  self.native=(S/'StudioBankShelfNative.cpp').read_text()
  self.owner=(S/'StudioRiverDryNative.cpp').read_text()
 def test_fail_closed_private(self):
  for s in ('TypedAdmitted','!A::Approved','!FileExact','GetCollisionTraceFlag()!=CTF_UseComplexAsSimple','Rim.Edges.size()!=141u','A::Triangles!=9727u'):
   self.assertIn(s,self.native)
  self.assertIn('inline constexpr bool Approved=false',self.native)
 def test_exact_final_terrain(self):
  for s in ('TerrainExact(*Field,Expected)','Terrain.Vertices().size()!=A::Vertices','Terrain.Indices().size()!=A::Indices','VisitTerrainEdge','ExactShoreTerrainContact','Burial<.02-1.e-6','MaxContactError'):
   self.assertIn(s,self.native)
 def test_actual_geometry_not_world_overlap(self):
  for s in ('C->LineTraceComponent','World->LineTraceSingleByChannel','World->SweepSingleByChannel','!Blocking.bBlockingHit','!Capsule.bBlockingHit','Capsule.GetComponent()!=C','SurfacePoint(Geometry','MaxLine>.2','MaxCaps>.2'):
   self.assertIn(s,self.native)
  self.assertNotIn('Direct.bBlockingHit',self.native)
 def test_live_clearance_and_no_hidden_blocker(self):
  self.assertIn('LiveClearance(Key,Envelope,LiveNear,LiveCanopy',self.owner)
  self.assertIn('BankShelf.BlocksEnvelope(Envelope,Frame)',self.owner)
  self.assertIn('OverlapBlockingTestByChannel',self.native)
  self.assertIn('Owner.RemoveInstanceComponent(C);C->DestroyComponent()',self.native)
  self.assertNotIn('SetVisibility(false)',self.native)
 def test_source_only_scope(self):
  self.assertIn('StudioHanamiS07BankShelf',self.owner)
  self.assertIn('HanamiPreview02ArtSurfaceRiparianScope()&&HanamiPreview02GroupedScope()',self.owner)
  self.assertIn('native_query_p95_ms=',self.native)
  self.assertIn('RegisterMs>4.||Query95>.50',self.native)
  self.assertIn('STUDIO_S07_SHELF_VIEW',self.native)
  self.assertIn('raster_pending=1',self.native)
  self.assertNotIn('SetViewTarget',self.native)
  self.assertNotIn('SetActorLocation',self.native)
if __name__=='__main__':unittest.main()

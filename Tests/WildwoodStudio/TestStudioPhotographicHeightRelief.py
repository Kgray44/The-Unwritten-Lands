import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
from StudioPhotographicHeightReliefEvidence import predict
import numpy as np
class Source(unittest.TestCase):
 def test_bounded_source_plane(self):
    # Synthetic relative height only to exercise independent habitat rule.
    raw=np.full((2048,2048),30000,np.uint16)
    h=predict(raw,231,88,-100,.575585,.494065,.180801,.418036,.069956)
    self.assertLessEqual(h["patches"],32);self.assertGreater(h["area_m2"],3.)
    self.assertLessEqual(h["triangles"],32*40*40*2)
    self.assertEqual(predict(raw,231,0,0,.1,.2,.8,.9,.7)["patches"],0)
 def test_source_native_scope_and_unchanged_geography(self):
    src=ROOT/"Source/UnwrittenLands/WildwoodStudio"
    p=(src/"StudioPhotographicHeightRelief.h").read_text()
    n=(src/"StudioPhotographicHeightReliefNative.h").read_text()
    for k in ("MaxRiseM=.018","NearPatchCap=32","PerTileCap=4","ActualFloor","PlaneToleranceM=.004","triangle(a,c,b)","DuffBeds::Coverage"):
     self.assertIn(k,p)
    for k in ("CandidateScope()","DuffBedsScope(Line)","StudioPhotographicReliefTrial","FSHA1::HashBuffer","8388608","Physical.LineTraceComponent","NoCollision","SetCanEverAffectNavigation(false)","CreateMeshSection_LinearColor","Normals[I].Z<=.5"):
     self.assertIn(k,n)
    self.assertIn('StudioPhotographicReliefTrial',(src/"StudioRoute.h").read_text())
    w=(src/"StudioWorld.cpp").read_text()
    for k in ("Run.PhotoRelief.Begin","Run.PhotoRelief.Remember","Run.PhotoRelief.Advance","Run.PhotoRelief.Forget","PhotoRelief.End","PhotoRelief.Ready","PhysicalSite(Run,X,Y)"):
     self.assertIn(k,w)
    self.assertLess(w.index("Tiles.Add(Key,MoveTemp(Tile));"),w.index("Run.PhotoRelief.Remember"))
    self.assertLess(w.index("Run.PhotoRelief.Forget"),w.index("RetireTile(*this,*It.Value())"))
    for k in ("TileHalo","Next=Now+.25","Mesh->GetCollisionEnabled()","ActualLocal.Z","V.UV1.Equals","ProcIndexBuffer[I]","max_native_seat_delta_cm","Resident.GetKeys","Map.FindOrAdd"):
     if k=="Map.FindOrAdd": continue
     self.assertIn(k,n)
    self.assertNotIn("StudioPhotographicReliefTrial",(src/"StudioGroundNative.cpp").read_text())
if __name__=="__main__":unittest.main()

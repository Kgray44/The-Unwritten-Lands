import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
S=R/"Source/UnwrittenLands/WildwoodStudio"
class WholeFloor(unittest.TestCase):
 def test_mesh_and_scope(self):
  h=(S/"HanamiWholeFloorGeometry.h").read_text()
  for x in ("MakeAdaptivePlan","MaxRiseM=.008","ResidentCap=25","FaceCap=145000","out.I.insert","gap<.0003","x=1","Smooth(0.,.30,edge)"):self.assertIn(x,h)
  r=(S/"StudioRoute.h").read_text();self.assertIn("StudioHanamiWholeFloorGeometry=",r);self.assertIn("!FParse::Param(Args,TEXT(\"StudioHanamiPhysicalGroundRelief\"))",r)
 def test_actual_native_owner(self):
  n=(S/"StudioHanamiWholeFloorNative.h").read_text();w=(S/"StudioWorld.cpp").read_text()
  for x in ("CreateMeshSection_LinearColor","LineTraceComponent","NoCollision","ReliefUVOrigin","SamePBR","ExactFile","old->LOD>tier","Private::Approved"):self.assertIn(x,n)
  self.assertIn("WholeFloor.Advance(*this,*Surface",w);self.assertIn("WholeFloor.Ready(*Stage,Log)",w);self.assertIn("WholeFloor.End(*this)",w)
  self.assertIn("Approved=false",(S/"StudioHanamiWholeFloorPrivate.h").read_text())
 def test_read_only_refresh_telemetry(self):
  n=(S/"StudioHanamiWholeFloorNative.h").read_text();w=(S/"StudioWorld.cpp").read_text();ui=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text()
  for x in ("STUDIO_HANAMI_WHOLE_FLOOR_REFRESH","actual->ProcVertexBuffer","HeightAt(double x","actual_native_buffer"):self.assertIn(x,n)
  self.assertIn("for(WildwoodStudio::ForestArt::Role Kind:",w);self.assertIn("FString AnchorGeometryDigest;",w)
  self.assertIn("P.Id==Run.WholeFloorAnchorId",w);self.assertIn("STUDIO_HANAMI_WHOLE_FLOOR_ANCHOR",w);self.assertIn("WholeFloorHitchScope",ui)
 def test_bounded_async_preparation(self):
  n=(S/"StudioHanamiWholeFloorNative.h").read_text()
  pure=n.split("static Buffers PrepareBuffers",1)[1].split("UProceduralMeshComponent* Submit",1)[0]
  for x in ("pos.Emplace(","norm[a]+=n","PrepareBuffers(out.Geometry)","Build(k,tier,data,sample)"):self.assertIn(x,pure)
  for x in ("NewObject<","LineTraceComponent","RegisterComponent","CreateMeshSection_LinearColor"):self.assertNotIn(x,pure)
  for x in ("TFuture<Prepared> Pending","if(!Pending.IsReady())return true","Pending.Consume()","Async(EAsyncExecution::ThreadPool","if(outside(key)||Tier(k,center)!=tier)","CurrentFaces-oldFaces+newFaces>FaceCap","FinishPlanning();for(auto& row:Tiles)","~FOwner(){FinishPlanning();}"):self.assertIn(x,n)
  self.assertIn("const auto Sample=[Mesh=&Run.Mesh]",(S/"StudioWorld.cpp").read_text())
  self.assertIn('StudioHanamiWholeFloorAsync=',(S/"StudioRoute.h").read_text())
 def test_source_material(self):
  a=(R/"Tools/Verdant/Studio/AuthorHanamiWholeFloorUV.py").read_text();self.assertIn("description(*v)",a);self.assertIn("old_packages()==old",a);self.assertIn("ReliefUVOrigin",a);self.assertIn("MP_WORLD_POSITION_OFFSET",a)
if __name__=="__main__":unittest.main()

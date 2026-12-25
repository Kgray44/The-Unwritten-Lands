import unittest
from pathlib import Path
P=Path(__file__).parent/'RiverRockOptical/Source/RiverRockOptical/Private/RiverRockOpticalMode.cpp'
class RiverNative(unittest.TestCase):
 def test_true_source_columns_and_dry_only(self):
  s=P.read_text(encoding='utf-8-sig')
  for t in ('GetMeshDescription(0)','GetTriangleVertices(ID)','Den=(B.X-A.X)*(C.Y-A.Y)','Out.AllHits.push_back(C)','Read.ThinColumns>0','SeatDryScan','BuildStudioAdaptive','Mesh.Vertices()','Mesh.Indices()','NoCollision','SetCanEverAffectNavigation(false)','FPlatformMisc::RequestExitWithStatus','FScreenshotRequest::RequestScreenshot','actual_terrain=%d','live_world_clearance=0','IsFullyStreamedIn','GetNumRemainingJobs()','P.DepthM<=.001','HasValidNaniteData()','Proxy->IsNaniteMesh()','Resource->NumResidentClusters','return ConfigureView()'):
   self.assertIn(t,s)
  self.assertNotIn('SetActorScale3D',s)
  self.assertNotIn('SavePackage',s)
if __name__=='__main__':unittest.main()

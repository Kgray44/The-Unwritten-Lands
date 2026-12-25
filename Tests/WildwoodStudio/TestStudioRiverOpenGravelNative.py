from pathlib import Path
import unittest
P=Path(__file__).parent/'RiverRockOptical/Source/RiverRockOptical/Private/RiverRockOpticalMode.cpp'
class OpenGravelNative(unittest.TestCase):
 def test_actual_exact_native_open_ground_and_depth(self):
  s=P.read_text(encoding='utf8')
  for t in ('RiverRockOpenGravelOptical','SelectExactOpen','Xs[]={-44.,176.,-16.}','Ys[]={-168.,-104.,-36.}','Zs[]={3.887650669,52.63790881,11.26750694}','Read.AllHits','SeatOpenGravel','prior_512_rejected=1','FRotationMatrix::MakeFromXY','RIVERROCK_OPEN_NATIVE_POSE','TransformPosition','GetProcMeshSection(0)','support_endpoints=%u support_delta_cm','GetCurrentBufferVisualizationMode()','SceneDepthWorldUnits','RIVERROCK_OPEN_BUFFER','SetViewMode(VMI_Lit)','NoCollision','SetCanEverAffectNavigation(false)','live_world_clearance=0','solid=0'):
   self.assertIn(t,s)
  self.assertNotIn('SetActorScale3D',s);self.assertNotIn('SavePackage',s)
if __name__=='__main__':unittest.main()

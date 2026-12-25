from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio/StudioRiverSuccession.h'
class RiverSuccession(unittest.TestCase):
 def test_real_authority_and_no_fake_velocity(self):
  h=R.read_text(encoding='utf-8-sig')
  for x in ('mesh.Query(x,y)','field.SurfaceSample(x,y)','field.Nodes()','nodes[best].Receiver','MeshWaterStageM','SignedBend*c.SignedBank','FlowKnown','c.Wet||c.Depth>.001','NoReceiver','NativeAdmission','HydraulicQualified','RootedWindQualified'):
   self.assertIn(x,h)
 def test_actual_stump_floor_shape_required(self):
  h=R.read_text(encoding='utf-8-sig');self.assertIn('source.size()<12',h);self.assertIn('p.Z',h);self.assertIn('hi-lo+.004>.025',h);self.assertIn('q.Wet||q.Channel||q.DepthM>.001',h);self.assertNotIn('GenerateMesh',h)
if __name__=='__main__':unittest.main()

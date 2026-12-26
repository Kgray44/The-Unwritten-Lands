import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
class Witness(unittest.TestCase):
 def test_scoped_deferred_readback(self):
  h=(R/'Source/UnwrittenLands/UI/StudioHanamiFrameAttribution.h').read_text()
  u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
  add=h[h.index('void Add('):h.index('void Flush()')]
  self.assertNotIn('UE_LOG',add)
  self.assertIn('Cap=8192',h)
  for k in ('GGameThreadTime','GRenderThreadTime','GRHIThreadTime','GSwapBufferTime','GGameThreadWaitTime','GGameThreadTimeCriticalPath'):self.assertIn(k,h)
  self.assertIn('no_exact_gpu_frame_association=1 deferred=1',h)
  self.assertIn('Attribution.Add(GFrameCounter,HanamiPriorFrame,Leg,WallMs',u)
  self.assertIn('Attribution.Flush();',u)
  self.assertIn('StudioHanamiFrameAttribution',route)
  self.assertIn('14417e02bec5f71502fde671b90fcb261f19e45a',route)
  compile((R/'Tests/WildwoodStudio/StudioHanamiFrameAttributionEvidence.py').read_text(),'<parser>','exec')
if __name__=='__main__':unittest.main()

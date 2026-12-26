import pathlib,unittest,tempfile,runpy
R=pathlib.Path(__file__).resolve().parents[2]
class Witness(unittest.TestCase):
 def test_source_scope_and_bounds(self):
  h=(R/'Source/UnwrittenLands/UI/StudioHanamiRenderTailTrace.h').read_text()
  u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
  for k in ('FTraceAuxiliary::EConnectionType::File','FTraceAuxiliary::IsConnected()','FileExists(*File)','bTruncateFile=false','bExcludeTail=true','SoftByteCap=256ll*1024*1024','SecondsCap=90.','if(!Owned)return;','HanamiRenderTailLeg%02d','rendercommands,rhicommands'):self.assertIn(k,h)
  self.assertIn('StudioHanamiRenderTailTrace',route)
  self.assertIn('StudioHanamiFrameAttribution',route)
  self.assertIn('RestoreCanonical();RestoreBuffer();Release();',u)
  self.assertGreaterEqual(route.count('TEXT("StudioHanamiRenderTailTrace")'),4)
  self.assertIn('for(const TCHAR* Visual:{TEXT("StudioHanamiMappedPigment"),TEXT("StudioHanamiCanonicalEye")',route)
  self.assertIn('RenderTail.Stop();Attribution.Flush();',u)
  self.assertIn('RenderTail.LegBegin(Leg)',u)
  self.assertIn('RenderTail.LegEnd(Leg)',u)
 def test_nested_exclusive(self):
  m=runpy.run_path(str(R/'Tests/WildwoodStudio/StudioHanamiRenderTailTraceEvidence.py'))
  with tempfile.TemporaryDirectory()as d:
   f=pathlib.Path(d)/'events.csv';f.write_text('ThreadId,ThreadName,TimerId,TimerName,StartTime,EndTime,Duration,Depth\n1,RenderThread,10,Parent,0,0.010,0.010,0\n1,RenderThread,11,Child,0.002,0.008,0.006,1\n1,RenderThread,12,Leaf,0.003,0.005,0.002,2\n')
   t=m['summarize'](f)['threads']['1']['timers']
   self.assertAlmostEqual(t['Parent']['exclusive_ms'],4.)
   self.assertAlmostEqual(t['Child']['exclusive_ms'],4.)
   self.assertAlmostEqual(t['Leaf']['exclusive_ms'],2.)
if __name__=='__main__':unittest.main()

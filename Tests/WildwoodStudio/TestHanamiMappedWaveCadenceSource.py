from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class T(unittest.TestCase):
 def test_scoped_real_owner_cadence_without_catchup(self):
  s=(R/'WildwoodStudio/StudioSurfaceWindTextureNative.h').read_text()
  self.assertIn('const bool bMappedCadence=MappedWaveNative::Scope(Isle.GetWorld(),Isle.HasAuthority())',s)
  self.assertIn('(bMappedCadence||GustFrontWitness::CPUStudyScope(Isle.GetWorld(),Isle.HasAuthority()))?.06:.1',s)
  self.assertIn('Now<StationSeriesStart+24.&&Now>=StationSeriesNext',s)
  self.assertIn('StationSeriesNext=Now+SamplePeriod',s)
  self.assertIn('StationSeries(Isle,MID,Now)',s)
  # Real nominal 0.1s owner ticks can arrive slightly below the previous
  # deadline. Demonstrate old double-skip and new true-tick-only policy.
  ticks=[0.,.099,.198,.297,.396,.495,.594]
  def selected(period):
   result=[];deadline=0
   for t in ticks:
    if t>=deadline:result.append(t);deadline=t+period
   return result
  self.assertEqual(selected(.1),[0.,.198,.396,.594])
  self.assertEqual(selected(.06),ticks)
 def test_one_actual_capture_and_immutable_worker(self):
  h=(R/'WildwoodStudio/StudioMappedWaveCapture.h').read_text()
  u=(R/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  for x in ('Delegate.IsBound()','Writer.IsValid()','FPaths::IsSamePath(FScreenshotRequest::GetFilename(),Path)','CapturedFrame=GFrameCounter','CapturedClock=Clock?Clock->GetServerWorldTimeSeconds():World->GetTimeSeconds()','TArray<FColor> Frozen=Pixels','[Frozen=MoveTemp(Frozen),Output,Width,Height]() mutable','FILEWRITE_NoReplaceExisting','Writer.Wait()','OwnerWorld.Reset()','actual_viewport=1 async_png=1'):
   self.assertIn(x,h)
  self.assertIn('WaveCapture.Cancel()',u);self.assertIn('WaveCapture.Begin(*GetWorld(),WavePending,WaveShots,WaveRequestFrame,Server)',u)
  self.assertIn('Captured.Frame,Captured.Bytes,Captured.Clock',u)
  self.assertIn('write_retired_frame=',u);self.assertIn('actual_capture_clock=1',u)
  self.assertIn('FScreenshotRequest::RequestScreenshot(WaveMaskPending,false,false)',u)
  self.assertIn('++WaveShots;if(WaveStage==3)++WaveBaseline;WaveNext=Server+.2',u)
if __name__=='__main__':unittest.main()

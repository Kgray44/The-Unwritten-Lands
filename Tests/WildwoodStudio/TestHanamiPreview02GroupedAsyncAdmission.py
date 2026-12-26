from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]
W=R/'Source/UnwrittenLands/WildwoodStudio'
class TestGroupedAsyncAdmission(unittest.TestCase):
 def test_typed_manifest_group_only(self):
  s=(W/'StudioWorld.cpp').read_text(encoding='utf-8-sig'); n=(W/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf-8-sig')
  self.assertIn('const bool TypedGroupedAsync=WildwoodStudio::HanamiPreview02GroupedScope();',s)
  self.assertIn('Run.AttendedAsyncDiagnostic=TypedGroupedAsync||(',s)
  self.assertIn('initial_full_halo_required=1 density_unchanged=1 release=0',s)
  self.assertIn('!FApp::IsUnattended()||!HanamiPreview02Scope()',n)
  self.assertIn('const Mask Admitted=Admit',n)
 def test_no_live_sync_after_real_full_halo(self):
  s=(W/'StudioWorld.cpp').read_text(encoding='utf-8-sig')
  self.assertIn('const bool FullNear=Complete(false,NearRadius),FullCanopy=Complete(true,CanopyRadius);',s)
  self.assertIn('if(FullNear&&FullCanopy&&(!Run.ColdPlanning||FullDrained))',s)
  self.assertIn('(Run.AttendedAsyncStarted||Run.ColdPlanning)&&!Precomputed',s)
  self.assertIn('Job.Result=Async(EAsyncExecution::ThreadPool',s)
  self.assertIn('Finish(AttendedNearJobs);Finish(AttendedCanopyJobs);',s)
  self.assertIn('constexpr int32 NearRadius=4,CanopyRadius=14',s)
  self.assertIn('if(!Run.CanopyTiles.Contains(N))return false;',s)
if __name__=='__main__':unittest.main()

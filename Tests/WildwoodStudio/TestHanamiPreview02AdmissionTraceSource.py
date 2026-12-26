import unittest
from pathlib import Path
class Preview02AdmissionTrace(unittest.TestCase):
    def test_exact_disposable_only_fail_fast_and_no_silent_gate(self):
        root=Path(__file__).resolve().parents[2]
        native=(root/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
        read=native.split('HanamiPreview02::Mask ReadPreview02(){',1)[1].split('\n#endif',1)[0]
        self.assertEqual(read.count('return Off;'),2) # no request or explicit Reject callback
        for marker in ('scope_flags','profile_directory_or_saved_scope','revision_not_full40','project_directory','switch_scope','required_switch','eye_pair_scope','group_scope','survey_scope','fixture_route_profile','abs_log_scope','manifest_sha1','manifest_read_or_digest','manifest_rows_or_identity','group_mask','transformation_menu_scope','transformation_only_fixture','fixture_review_rows','loaded_module_identity','typed_policy'):
            self.assertIn('TEXT("'+marker+'")',read)
        self.assertIn('DisposableFailFast=bFixtureProfile&&!bOwnerProfile&&FApp::IsUnattended()',read)
        self.assertIn('if(DisposableFailFast){FPlatformMisc::RequestExitWithStatus(false,1);}',read)
        self.assertIn('ModuleUnderProject&&ActualDigest==Lines[3]',read)
        self.assertIn('if(!HanamiPreview02Requested())return Off;',read)
        self.assertIn('static const auto Admitted=ReadPreview02()',native)
if __name__=='__main__':unittest.main()

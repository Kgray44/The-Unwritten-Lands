import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
S=ROOT/'Source/UnwrittenLands/WildwoodStudio'
class Test(unittest.TestCase):
    def test_fail_closed(self):
        src=(S/'StudioHanamiAttendedPreview.h').read_text(encoding='utf-8')
        for x in ('WITH_EDITOR && UE_BUILD_DEVELOPMENT','__has_include("StudioHanamiAttendedPreviewPrivate.h")','FApp::IsUnattended()','ApprovedResearch','ApprovedCResearch','ReceiptSHA1','BytesToHex','StudioHanamiResearchProfiles','FPaths::IsSamePath(Project','TSet<FString> Seen'):
            self.assertIn(x,src)
        self.assertFalse((S/'StudioHanamiAttendedPreviewPrivate.h').exists())
        self.assertNotIn('TEXT("WaymarkTest")',src);self.assertNotIn('TEXT("RenderOffscreen")',src)
    def test_separate_destination(self):
        r=(S/'StudioRoute.h').read_text(encoding='utf-8');w=(S/'StudioWorld.cpp').read_text(encoding='utf-8')
        self.assertIn('HanamiAttendedOption)&&!World->URL.HasOption(HanamiOption)',r)
        self.assertIn('if(World->URL.HasOption(HanamiAttendedOption))return false',r)
        self.assertIn('HanamiAttendedPreviewRequested()&&!HanamiAttendedPreviewCommandScope()',r)
        self.assertIn('HanamiAttendedPreviewEnabled(World)',w)
        self.assertIn('automatic_walk=0 publication=0',w)
    def test_qualified_options(self):
        h=(S/'StudioHanamiAttendedPreview.h').read_text(encoding='utf-8')
        for x in ('V9!=HanamiAttendedPrivate::ApprovedV9Meadow','((C||Irregular)&&!V9)','Irregular!=HanamiAttendedPrivate::ApprovedIrregularMeadow','Stable!=HanamiAttendedPrivate::ApprovedStableStreamPacing','-IrregularMeadow','-StableStream'):self.assertIn(x,h)
        w=(S/'StudioWorld.cpp').read_text(encoding='utf-8')
        self.assertIn('!WildwoodStudio::HanamiAttendedPreviewEnabled(World)&&(!FApp::IsUnattended()',w)
        p=(ROOT/'Tools/WildwoodStudio/PlayHanamiResearchPreview.py').read_text(encoding='utf-8')
        for x in ('actual_native_qualification','independent_review_accepted','approved_irregular_meadow','approved_stable_stream_pacing',"native[key] is o[key]"):self.assertIn(x,p)
    def test_actual_attended_readback(self):
        h=(ROOT/'Source/UnwrittenLands/UI/WayfinderHUD.cpp').read_text(encoding='utf-8')
        for x in ('HanamiAttendedPreviewCommandScope()','IsMovingOnGround()','PC->IsLocalController()','PC->IsInputKeyDown(EKeys::W)','STUDIO_HANAMI_ATTENDED_CONTROL','automation=0','Pawn->GetActorLocation()'):
            self.assertIn(x,h)
    def test_launcher(self):
        p=(ROOT/'Tools/WildwoodStudio/PlayHanamiResearchPreview.py').read_text(encoding='utf-8')
        for x in ('actual_attended_smoke_pass','actual_return_reentry','actual_no_ordinary_save_mutation','actual_performance_accepted','visual_accepted','if not args.launch','HanamiPrivatePreview01','StudioHanamiResearchProfiles',"with dst.open('xb')"):
            self.assertIn(x,p)
        for x in ("'-WaymarkTest'","'-RenderOffscreen'","'-StudioHanamiWalk'","'-WildwoodStudioCoverage'","'-StudioLocalPreviewV1'"):
            self.assertNotIn(x,p)
if __name__=='__main__':unittest.main()

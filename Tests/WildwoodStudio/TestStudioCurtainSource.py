import pathlib,unittest,ast
R=pathlib.Path(__file__).resolve().parents[2]
class Curtain(unittest.TestCase):
    def test_owned_input_not_global_pause(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp').read_text()
        k=(R/'Source/UnwrittenLands/Keybinds.cpp').read_text()
        for t in ('SetIgnoreMoveInput(true)','SetIgnoreLookInput(true)','SetIgnoreMoveInput(false)','SetIgnoreLookInput(false)','FlushPressedKeys','WildwoodStudioCurtainReview','WildwoodStudio::Visiting'):
            self.assertIn(t,s)
        self.assertNotIn('SetPause(',s);self.assertNotIn('ResetIgnoreMoveInput',s)
        self.assertIn('FieldHUD->StudioEntryBlocked()',k);self.assertIn('Params.Key!=EKeys::Escape',k)
    def test_actual_residency_and_fade(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp').read_text()
        a=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text()
        t=(R/'Tools/StudioNative.py').read_text();ast.parse(t)
        for token in ('StudioArrivalResident','StudioGroundTextureReadback','StudioCurtainResidentFrame+180','StudioCurtainReadyStreak>=2','StudioCurtainReveal)/.45','STUDIO_CURTAIN_RELEASED'):
            self.assertIn(token,s)
        self.assertIn('STUDIO_CURTAIN_READY',t);self.assertIn('actual player curtain',t.lower())
        self.assertIn('RequestStudioVisualReadiness',a);self.assertIn('R.NumResidentClusters>=Threshold',a)
        self.assertIn('ComponentHasTag(TEXT("StudioNativeTree"))',a)
        self.assertNotIn('FlushRenderingCommands()',a)
    def test_attended_keeps_native_threshold_and_bounded_prefetch(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp').read_text(encoding='utf8')
        h=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.h').read_text(encoding='utf8')
        a=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text(encoding='utf8')
        a=a[a.index('void RequestStudioVisualReadiness('):a.index('FStudioWindModeLease::~')]
        for token in ('HanamiAttendedPreviewEnabled','Bounds.GetBox()','Box.IsValid==0','ComputeSquaredDistanceToPoint(Eye)','NearDistance>7200.','DotProduct(Offset,Aim)+Radius','R.NumResidentClusters>=Threshold','FMath::Max(32u,R.NumRootPages*16u)','Sources.Num()>0&&Missing==0&&Count==Sources.Num()','IsSafeForRendering()','RuntimeResourceID!=MAX_uint32','AttendedPrefetched.Num()<10','!State->AttendedPrefetched.Contains','PrefetchResource(&R,30u)','STUDIO_CURTAIN_PROBE','STUDIO_CURTAIN_SOURCE'):
            self.assertIn(token,a)
        self.assertIn('AttendedPrefetched',h);self.assertIn('LastReadyResourceIds',h)
        self.assertIn('ActualIds==State->LastReadyResourceIds',a)
        self.assertIn('STUDIO_CURTAIN_ATTENDED_HUD',s)
        self.assertIn('FMath::Min(StudioCurtainReadyStreak+1,ActualStreak)',s)
        self.assertIn('StudioCurtainResidentFrame+180',s);self.assertIn('StudioCurtainReadyStreak>=2',s)
        self.assertNotIn('SetConsoleVariable',a);self.assertNotIn('SetPause(',s)
        menu=(R/'Source/UnwrittenLands/UI/WayfinderMenu.cpp').read_text(encoding='utf8')
        self.assertIn('HanamiAttendedPreviewCommandScope()?TEXT("Hanami - Rosewater")',menu)
        self.assertIn('The visit is not saved.',menu);self.assertIn('Flowering grove / independent no save',menu)
if __name__=='__main__':unittest.main()

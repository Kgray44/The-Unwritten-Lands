from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class NativeOwnerCapture(unittest.TestCase):
    def test_native_key_owner_and_readonly_review(self):
        owner=(ROOT/'Keybinds.cpp').read_text(encoding='utf8');bridge=(ROOT/'CompassNative/NativeSettings.cpp').read_text(encoding='utf8');services=(ROOT/'UI/CompassManualServices.cpp').read_text(encoding='utf8')
        pure=owner.split('bool AHorizonController::CanBindLocalKey',1)[1].split('bool AHorizonController::BindLocalKey',1)[0]
        self.assertIn('AllowedBinding(Physical)',pure);self.assertNotIn('StoreKeys',pure)
        review=bridge.split('Result FNativeSettings::ReviewBinding',1)[1].split('Result FNativeSettings::BeginCompare',1)[0]
        for t in ('CanBindLocalKey','PrimaryBinding::Review','Impl->Read(Key,true)','Impl->Prepare','Out.Before','Out.After'):self.assertIn(t,review)
        self.assertNotIn('BindLocalKey(',review.replace('CanBindLocalKey(',''));self.assertNotIn('StoreKeys',review)
        stage=services.split('Services->StageBinding=',1)[1].split('Services->Apply=',1)[0]
        for t in ('ReviewedBindingRevision','CurrentContext().ProfileId','CurrentContext().WorldId','ReviewBinding(State->ReviewedBindingId','Same(Prior.Before,Fresh.Before)','Same(Prior.After,Fresh.After)','Reading.Locked','Fresh.Controller.Get()!=Prior.Controller.Get()','Fresh.World.Get()!=Prior.World.Get()','EditMany(Fresh.After)'):self.assertIn(t,stage)
        self.assertNotIn('BindLocalKey',stage);self.assertNotIn('Apply(',stage)
    def test_actual_input_capture_and_recovery(self):
        ui=(ROOT/'UI/CompassManual.cpp').read_text(encoding='utf8')
        for t in ('OnPreviewMouseButtonDown','CaptureBindingKey(E.GetEffectingButton())','if(BindingListening){if(!E.IsRepeat())CaptureBindingKey(K)','BindingDeadline=FPlatformTime::Seconds()+20.','BindingDeadline=FPlatformTime::Seconds()+30.','BindingCaptureId.IsSet()','HasFocusedDescendants()','!FSlateApplication::Get().IsActive()','Stage reviewed keys','Reviewed key(s) staged. Apply','if(D->Type==Compass::Kind::Binding){BeginBindingCapture(Id);return;}','Root->SetEnabled(TAttribute<bool>::CreateLambda'):
            self.assertIn(t,ui)
    def test_actual_focus_witness_does_not_bypass_any_guard(self):
        ui=(ROOT/'UI/CompassManual.cpp').read_text(encoding='utf8')
        route=(ROOT/'UI/WayfinderCompassReview.cpp').read_text(encoding='utf8')
        for stage in ('begin','interaction_cancel','widget_focus_lost','tick_cancel'):
            self.assertIn('COMPASS_BINDING_LEASE stage='+stage,ui)
        self.assertEqual(ui.count('FPlatformTime::Seconds()>=BindingDeadline||!FSlateApplication::Get().IsActive()||!FApp::HasFocus()'),2)
        self.assertIn('(!HasKeyboardFocus()&&!HasFocusedDescendants())',ui)
        self.assertIn('COMPASS_BINDING_ROUTE_FOCUS',route)
        self.assertIn('return Fail(TEXT("actual native listening field; see binding lease witness"))',route)
        self.assertNotIn('FApp::SetHasFocusFunction',ui+route)
    def test_negative_offscreen_safety_is_separate_from_positive_route(self):
        route=(ROOT/'UI/WayfinderCompassReview.cpp').read_text(encoding='utf8')
        self.assertIn('CompassFocusSafetyReview',route)
        self.assertIn('P->BindingListening||P->BindingCaptureId.IsSet()||P->Pending()!=0||!DefaultKeys()',route)
        self.assertIn('if(FocusSafetyRoute&&FApp::HasFocus())',route)
        self.assertIn('Menu->ReviewDisplayPending()!=FIntPoint(1280,720)',route)
        self.assertIn('const bool RevertRequested=Go(TEXT("Revert"))',route)
        self.assertIn('negative windowed test unexpectedly admitted a preview; real Revert restored; no Keep',route)
        self.assertIn('positive_capture=NOT_RUN timeout=NOT_RUN keep=NOT_RUN physical_focus_loss=NOT_RUN hdr=NOT_RUN',route)
        self.assertNotIn('FApp::SetHasFocusFunction',route)
    def test_safe_display_owner_rechecks_real_state(self):
        ui=(ROOT/'UI/WayfinderVideo.cpp').read_text(encoding='utf8')
        preview=ui.split('void SWayfinderMenu::Preview()',1)[1].split('CompassNative::DisplayPreview::Observation',1)[0]
        self.assertIn('FieldVideo::Preview(true)',preview);self.assertIn('PreviewSurface=Client->Viewport',preview);self.assertIn('PreviewMonitorKey=Now.Key',preview)
        check=ui.split('Observation SWayfinderMenu::ObserveDisplayPreview()',1)[1].split('bool SWayfinderMenu::RevertTimer',1)[0]
        for t in ('FApp::HasFocus()','Surface==PreviewSurface','Now.Key==PreviewMonitorKey','Surface->GetSizeXY()==PendingSize','Surface->GetWindowMode()==PendingMode','FieldVideo::Good(Now,HDRDraft)','World==PreviewWorld.Get()'):self.assertIn(t,check)
        commit=ui.split('void SWayfinderMenu::FinishPreview',1)[1].split('void SWayfinderMenu::Cleanup',1)[0]
        self.assertIn('Keep=Keep&&CompassNative::DisplayPreview::CanKeep(ObserveDisplayPreview())',commit);self.assertIn('FieldVideo::Preview(false)',commit);self.assertIn('RequestResolutionChange(CurrentSize.X,CurrentSize.Y,CurrentMode,false)',commit)
        self.assertLess(commit.index('CanKeep(ObserveDisplayPreview())'),commit.index('ConfirmVideoMode()'))
if __name__=='__main__':unittest.main()

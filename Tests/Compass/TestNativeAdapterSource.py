"""Small source-contract tests only; no UE startup, graphics, disk migration or hardware claim."""
import re
import unittest
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/'Source/UnwrittenLands'
BRIDGE=(SRC/'CompassNative/NativeSettings.cpp').read_text(encoding='utf8')
PREF=(SRC/'UI/WayfinderPreferences.cpp').read_text(encoding='utf8')
PREF_HEADER=(SRC/'UI/WayfinderPreferences.h').read_text(encoding='utf8')
FIELD=(SRC/'UI/FieldVideo.h').read_text(encoding='utf8')
VIDEO=(SRC/'UI/WayfinderVideo.cpp').read_text(encoding='utf8')
BINDINGS=(SRC/'Keybinds.cpp').read_text(encoding='utf8')

class NativeAdapterSource(unittest.TestCase):
    def test_fixed_ids_and_real_owner_keymap(self):
        ids=re.findall(r'Def\("([A-Za-z0-9_.-]+)"',BRIDGE)
        self.assertEqual(len(ids),len(set(ids)))
        self.assertGreaterEqual(len(ids),85)
        self.assertIn('AHorizonController::Bindings()',BRIDGE)
        self.assertIn('Narrow(R.Original.ToString())',BRIDGE)
        self.assertIn('PC->BoundKey(Entry->LogicalKey)',BRIDGE)
        self.assertIn('PC->BindLocalKey(First->LogicalKey,Target,Reason)',BRIDGE)
        stock=BINDINGS.split('static const TArray<FExplorerKey>& StockBindings()')[1].split('return Keys;')[0]
        self.assertEqual(len(re.findall(r'\{EKeys::',stock)),42)
        self.assertIn('FlushPressedKeys()',BINDINGS)
    def test_actual_profile_and_glider_owner_fields(self):
        profile=PREF_HEADER.split('struct FWayfinderOptions')[1].split('// Read on local HUD')[0]
        for name in ('Scale','HighContrast','ReducedMotion','Grid','Master','FieldOfView','Blur','DaylightTenths','Wind','Surf','Rain','Steps','Mouse','Stick','DeadZone','InvertMouse','InvertStick','Distance','Gaze'):
            self.assertRegex(profile,r'\b'+name+r'\b')
            if name!='Gaze':self.assertRegex(BRIDGE,r'(?:&FWayfinderOptions::|S\.Profile\.)'+name+r'\b')
        self.assertIn('Pref->Apply(Next.Profile)',BRIDGE)
        self.assertIn('Pref->SetGliderMouseSteering(Next.MouseSteering)',BRIDGE)
        self.assertIn('Pref->SetGliderHandling(Next.Center,Next.Smoothing)',BRIDGE)
        self.assertIn('Pref->CanStoreGliderSteering()',BRIDGE)
        self.assertIn('Pref->CanStoreGliderHandling()',BRIDGE)
        self.assertIn('return CanWriteGlider;',PREF_HEADER)
        self.assertIn('return CanWriteGliderHandling;',PREF_HEADER)
        self.assertIn('return CanWriteFPS;',PREF_HEADER)
    def test_audio_neutral_reset_owner(self):
        self.assertIn('SetTransientPrimaryVolume(Options.Master>=0 ? Options.Master*.01f : 1.f)',PREF)
        self.assertIn('if (Changed) ApplyAudio();',PREF)
        self.assertNotIn('if (Options.Master >= 0) World->GetAudioDevice()->SetTransientPrimaryVolume',PREF)
    def test_every_radiance_option_mapped_and_actual_readbacks(self):
        fields=FIELD.split('struct FQuality')[1].split('bool operator==')[0]
        for name in ('Hardware','Sun','Lumen','Fog','Reflections','Samples','Shelter','Grid','Clouds','Contact','Distance','AO','Indirect','AA','Sharp','Dynamic','Focus','Bloom','Flare','Grain','Fringe'):
            self.assertRegex(fields,r'\b'+name+r'\b')
            self.assertIn('&FieldVideo::FQuality::'+name,BRIDGE)
        for name in ('FieldVideo::TracingState()', 'FieldVideo::Quality()', 'FieldVideo::Save(Next.Quality)', 'Radiance::LastRaster'):
            self.assertIn(name,BRIDGE)
        owner=(SRC/'UI/FieldVideo.cpp').read_text(encoding='utf8')
        for name in ('r.Lumen.DiffuseIndirect.Allow','r.Lumen.Reflections.Allow','GetCastRaytracedShadow()', 'r.VolumetricFog'):
            self.assertIn(name,owner)
        self.assertIn('Timing::Restart',BRIDGE)
    def test_risky_display_does_not_invent_direct_commit(self):
        self.assertIn('Timing::ConfirmedPreview',BRIDGE)
        self.assertIn('if(G==Group::DisplayRisk)return Result::Reject',BRIDGE)
        self.assertNotIn('RequestResolutionChange(',BRIDGE)
        self.assertNotIn('FieldVideo::Present(',BRIDGE)
        self.assertNotIn('FieldVideo::Confirm(',BRIDGE)
        self.assertRegex(VIDEO,r'PreviewEnds\s*=\s*FPlatformTime::Seconds\(\)\s*\+\s*15\.;')
        self.assertIn('FinishPreview(false)',VIDEO)
        self.assertIn('FieldVideo::Good(Now,HDRDraft)',VIDEO)
        self.assertIn('NeedsConfirmedDisplayRoute',BRIDGE)
    def test_shared_native_render_scale_and_safe_group_transaction(self):
        self.assertIn('WayfinderII::RenderScale::Apply(Prior.Levels->ResolutionQuality,*Next.Levels,Driver)',BRIDGE)
        self.assertIn('Scalability::IsTemporaryQualityLevelActive()',BRIDGE)
        self.assertIn('U->ScalabilityQuality=Scalability::GetQualityLevels()',BRIDGE)
        self.assertIn('V.Rollback=',BRIDGE)
        self.assertIn('Native owner requested readback disagrees:',BRIDGE)
        policy=(SRC/'CompassNative/BindingPlan.h').read_text(encoding='utf8')
        self.assertIn('PrimaryBinding::Make(Current,Desired)',BRIDGE)
        self.assertIn('Two actions would use the same physical key.',policy)
        self.assertIn('Use native capture to confirm a swap.',policy)
    def test_no_fake_world_physics_or_private_consent(self):
        self.assertNotIn('SetGravityZ(',BRIDGE)
        self.assertNotIn('GravityScale=',BRIDGE)
        self.assertNotIn('Scope::World',BRIDGE)
        self.assertNotRegex(BRIDGE,r'Def\("(?:World|Physics|Consent)\.')

    def test_only_real_walk_lens_effects_preview(self):
        rows=re.findall(r'Def\("(Graphics\.Image\.[A-Za-z]+)"[^\n]+\n    E\.back\(\)\.D\.Previewable=true;',BRIDGE)
        self.assertEqual(set(rows),{'Graphics.Image.DepthOfField','Graphics.Image.Bloom','Graphics.Image.LensFlare','Graphics.Image.FilmGrain','Graphics.Image.ColorFringe'})
        self.assertEqual(BRIDGE.count('D.Previewable=true;'),5)
        self.assertIn('Impl->CheckContext(*E)',BRIDGE)
        self.assertIn('FieldVideo::BeginLensComparison(Impl->PC.Get(),Effect,Selected)',BRIDGE)
        self.assertIn('FNativeSettings::~FNativeSettings(){EndCompare();}',BRIDGE)
        self.assertIn('EndCompare();return Impl->Write(G,Changes,false)',BRIDGE)
        self.assertIn('EndCompare();return Impl->Write(G,Changes,true)',BRIDGE)
    def test_lens_preview_scoped_nonpersistent_and_cancellable(self):
        owner=(SRC/'UI/FieldVideo.cpp').read_text(encoding='utf8')
        lens=(SRC/'UI/WayfinderLens.cpp').read_text(encoding='utf8')
        transient=owner.split('uint64 BeginLensComparison(')[1].split('bool Good(')[0]
        self.assertIn('PC->PlayerCameraManager->UpdateCamera(0.f)',transient)
        self.assertIn('LensLease.Sampled',transient)
        self.assertIn('FQuality Lens=Live;',transient)
        self.assertIn('LensLease.Token!=Token',transient)
        self.assertIn('LensLease.Deadline=FPlatformTime::Seconds()+8.',transient)
        self.assertIn('Screen.Key!=LensLease.Display',transient)
        self.assertIn('Screen.Active!=LensLease.DisplayHDRActive',transient)
        self.assertIn('LensLease.Viewer.Get()==Viewer',transient)
        self.assertEqual(set(re.findall(r'Lens\.([A-Za-z]+)=LensLease\.Pending',transient)),{'Focus','Bloom','Flare','Grain','Fringe'})
        for forbidden in ('GConfig','Store(', 'Save(', 'SetPause(', 'Present(', 'Override(TEXT(', 'Live='):
            self.assertNotIn(forbidden,transient)
        guards=owner.split('struct FLensLease')[1].split('const FName Tag')[0]
        for guard in ('GetNumLocalPlayers()!=1','NM_Standalone','GetViewTarget()!=PC->GetPawn()','PC->GetWorld()==LensLease.World.Get()', 'PC->GetPawn()==LensLease.Pawn.Get()', 'FApp::HasFocus()', 'IsForegroundWindow()', 'GetSizeXY()==LensLease.Size','GetWindowMode()==LensLease.Mode','IsHDRViewport()==LensLease.HDR'):
            self.assertIn(guard,guards)
        for handler in ('void Save(const FQuality& Q)','void Present(const FOutput& V)','void Confirm(const FOutput& V,const FString& Key)'):
            self.assertIn(handler+'\n{\n    if (LensLease.Token) ClearLensComparison(true);',owner)
        self.assertIn('if (ActiveNow && LensLease.Token) ClearLensComparison(true)',owner)
        self.assertIn('FieldVideo::Camera(Grade,Surface && Surface->IsHDRViewport(),PC,View.PostProcessBlendWeight);',lens)
        self.assertIn('BlendWeight<=0.f',transient)
        self.assertIn('else FieldVideo::NonWalkingCamera(PC);',lens)

    def test_measurement_profile_uses_canonical_owner_and_atomic_file(self):
        for field in ('Altitude','FieldDistance','FieldSpeed','FlightSpeed','VerticalSpeed','LiftForce'):
            self.assertIn('Def("Units.'+field+'",Group::Measurement',BRIDGE)
        self.assertIn('Pref->CanStoreMeasurements()',BRIDGE)
        self.assertIn('S.Measurements=Pref->Measurements()',BRIDGE)
        self.assertIn('Pref->SetMeasurements(Next.Measurements)',BRIDGE)
        self.assertIn('MeasurementPath=Directory()/TEXT("Measurements.v1.txt")',PREF)
        self.assertIn('CanWriteMeasurements=LoadMeasurement(MeasurementPath,MeasurementOptions,MeasurementOriginal)',PREF)
        loader=PREF.split('bool LoadMeasurement(')[1].split('void UWayfinderPreferences::ReadProfile()')[0]
        self.assertIn('MeasurementProfile::Decode(Bytes)',loader)
        self.assertIn('Size>64',loader)
        store=PREF.split('bool UWayfinderPreferences::SetMeasurements(')[1].split('bool UWayfinderPreferences::SetGliderMouseSteering(')[0]
        for proof in ('Prior!=MeasurementOriginal','FILEWRITE_NoReplaceExisting','Stage->Flush(true)','MOVEFILE_WRITE_THROUGH','MOVEFILE_REPLACE_EXISTING','Check!=Draft','Readback!=Next','MeasurementOptions=Draft'):
            self.assertIn(proof,store)
        self.assertNotIn('Files.Move(*MeasurementPath,*Temp,true',store)
    def test_measurement_formatting_at_actual_player_display_only(self):
        fields=(SRC/'UI/WayfinderInstruments.cpp').read_text(encoding='utf8')
        flight=(SRC/'FieldGuide.cpp').read_text(encoding='utf8')
        presentation=(SRC/'CompassNative/Measurements.h').read_text(encoding='utf8')
        self.assertIn('Compass::Units::Convert(Value,Source,Destination)',presentation)
        for name in ('DistanceText(Floor,1,true)','FieldSpeedText(Speed,1)','FieldSpeedText(Sample.Water.ParticleVelocity.Size2D()*.01,2)','SmallDepthText(Sample.Water.MeanDepth)','DistanceText((Sample.Water.SurfaceZ-SeaZ)*.01,2,true)','DistanceText(Sample.Water.MeanDepth*.01,2)','AltitudeText(Metres)','DistanceText(15.,0)'):
            self.assertIn(name,fields)
        self.assertIn('LastAltitudeM=Metres;',fields)
        self.assertIn('const FVector Step = FVector(Toward, 0.) * 1500.;',fields)
        for name in ('FlightSpeedText(Flight.AirspeedMs)','VerticalText(Flight.VerticalMs)','LiftText(Flight.LiftN)'):
            self.assertIn(name,flight)
        self.assertIn('Flight=Rig->FieldReadout()',flight)

    def test_actual_tracing_partial_coverage_and_restart_classification(self):
        owner=(SRC/'UI/FieldVideo.cpp').read_text(encoding='utf8')
        policy=(SRC/'Radiance/TracingPolicy.h').read_text(encoding='utf8')
        core=(SRC/'Compass/Settings.h').read_text(encoding='utf8')
        self.assertIn('AnyLumen(Trace.GI,Trace.Reflections)',BRIDGE)
        self.assertNotIn('Trace.GI&&Trace.Reflections',BRIDGE)
        self.assertIn('Active coverage: %s',BRIDGE)
        self.assertIn('Hardware Lumen: saved %s / renderer gate %s',BRIDGE)
        self.assertIn('Actual.MasterControlBlocked',BRIDGE)
        self.assertIn('V.RestartPending=',BRIDGE)
        self.assertIn('RendererOwner()',BRIDGE)
        self.assertIn('S.GI=Radiance::Tracing::EffectiveLumen',owner)
        self.assertIn('S.Reflections=Radiance::Tracing::EffectiveLumen',owner)
        self.assertIn('Master->TestFlags(ECVF_ReadOnly)',owner)
        self.assertIn('>=ECVF_SetByCommandline',owner)
        self.assertIn('return GI || Reflections;',policy)
        self.assertIn('Capable && SavedMaster!=ActiveMaster && !ControlBlocked',policy)
        self.assertIn('OwnerRestartPending(*d,a,*out.Effective,*desired)',core)
        self.assertIn('result.Deferred.emplace(p.first,p.second)',core)
        self.assertIn('result.RestartRequired.insert(p.first)',core)
        self.assertIn('result.RestartRequired.clear()',core)

if __name__=='__main__':unittest.main()

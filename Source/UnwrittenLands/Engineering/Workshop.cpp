#include "IngenuityBench.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "StoreReview.h"
#include "Mount.h"
#include "ForgeInput.h"
#include "ForgePanel.h"
#include "ForgeReview.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#endif

namespace
{
const FGuid TestWorld(0x49474501,1,1,1);
const TCHAR* NextPart[]={TEXT("Bed and two tanks"),TEXT("Gate and turbine"),
    TEXT("Gearbox and winch"),TEXT("Generator, lamp and pump"),TEXT("Assembly complete")};

#if WITH_EDITOR
// Only the scripted Entry test may write this fixed fixture payload. Never
// search other profiles, overwrite a file or deserialize a foreign record.
bool ReviewCheckpoint(TArray<uint8>& Bytes,bool Loading)
{
    const TCHAR* Args=FCommandLine::Get();
    FString Root;
    if (!FParse::Param(Args,TEXT("SaveToUserDir")) || !FParse::Param(Args,TEXT("WaymarkTest")) ||
        !FParse::Param(Args,TEXT("IngenuityReview")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
        !FParse::Param(Args,TEXT("unattended")) || FParse::Param(Args,TEXT("IngenuityField")) ||
        !FParse::Value(Args,TEXT("UserDir="),Root) || Root.IsEmpty() || FPaths::IsRelative(Root) ||
        Bytes.Num()!=136) return false;
    FPaths::NormalizeDirectoryName(Root);
    const FString Leaf=FPaths::GetCleanFilename(Root);
    if (Leaf.Len()!=28 || !Leaf.StartsWith(TEXT("IGE02-Review-")) || Leaf[21]!='-') return false;
    for (int32 I=13;I<28;++I) if (I!=21 && !FChar::IsDigit(Leaf[I])) return false;
    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Mill-1541.igen"));
    if (!FPaths::IsUnderDirectory(Path,Root)) return false;
    auto& Files=IFileManager::Get();
    if (!Loading)
    {
        // The generic platform writer need not honor NoReplaceExisting.
        if (Files.FileExists(*Path) || !FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes.GetData(),Bytes.Num()),*Path,
                &Files,FILEWRITE_NoReplaceExisting) || Files.FileSize(*Path)!=136) return false;
    }
    else
    {
        TArray<uint8> Reloaded;
        if (Files.FileSize(*Path)!=136 || !FFileHelper::LoadFileToArray(Reloaded,*Path) ||
            Reloaded!=Bytes) return false;
        Bytes=MoveTemp(Reloaded);
    }
    UE_LOG(LogTemp,Display,TEXT("INGENUITY checkpoint %s bytes=%d"),Loading ? TEXT("read") : TEXT("write"),Bytes.Num());
    return true;
}
#endif
}

AIngenuityMode::AIngenuityMode()
{
    PlayerControllerClass=AIngenuityPlayer::StaticClass();
    DefaultPawnClass=nullptr;
    HUDClass=AIngenuityPanel::StaticClass();
}

void AIngenuityMode::StartPlay()
{
    Super::StartPlay();
    UWorld* W=GetWorld();
    auto* PC=Cast<AIngenuityPlayer>(W->GetFirstPlayerController());
    if (!PC || GetNetMode()!=NM_Standalone) return;
    bool UseForge=false;
#if WITH_EDITOR
    UseForge=FParse::Param(FCommandLine::Get(),TEXT("IngenuityForge"));
#endif
    if (!UseForge)
    {
        auto* Bench=W->SpawnActor<AIngenuityBench>();
        if (!Bench) return;
        PC->Bench=Bench;
        Bench->StructureId=FGuid(0x42454e43,1,1,1);
    }
    const FVector Eye(-690,-85,305);
    auto* Cam=W->SpawnActor<ACameraActor>(Eye,(FVector(0,72,122)-Eye).Rotation());
    Cam->GetCameraComponent()->SetFieldOfView(60.f);
    Cam->GetCameraComponent()->bConstrainAspectRatio=false;
    auto& PP=Cam->GetCameraComponent()->PostProcessSettings;
    PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=true;
    PP.AutoExposureMinBrightness=PP.AutoExposureMaxBrightness=7.f;
    PP.bOverride_MotionBlurAmount=true;
    PP.MotionBlurAmount=0.f;
    PC->bAutoManageActiveCameraTarget=false;
    PC->SetViewTarget(Cam);
    auto* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-44,35,0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.84f,.63f));
    Sun->GetLightComponent()->SetIntensity(178.f);
    auto* Soft=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-28,-52,0));
    Soft->GetLightComponent()->SetLightColor(FLinearColor(.63f,.81f,1.f));
    Soft->GetLightComponent()->SetCastShadows(false);
    Soft->GetLightComponent()->SetIntensity(55.f);
    auto* Fill=W->SpawnActor<APointLight>(FVector(-230,190,300),FRotator::ZeroRotator);
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->GetLightComponent()->SetLightColor(FLinearColor(.45f,.7f,1.f));
    Fill->GetLightComponent()->SetIntensity(16000.f);
    auto* Floor=W->SpawnActor<AStaticMeshActor>(FVector(0,0,-18),FRotator::ZeroRotator);
    auto* Surface=Floor->GetStaticMeshComponent();
    Surface->SetMobility(EComponentMobility::Movable);
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Surface->SetWorldScale3D({180,180,.2});
    if (auto* Mat=Surface->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.012f,.031f,.038f));
#if WITH_EDITOR
    const TCHAR* Args=FCommandLine::Get();
    if (UseForge)
    {
        const bool Manual=FParse::Param(Args,TEXT("ForgePlay"));
        const bool Auto=FParse::Param(Args,TEXT("ForgeReview"));
        const bool Private=FParse::Param(Args,TEXT("WaymarkTest")) && FParse::Param(Args,TEXT("SaveToUserDir")) &&
            FParse::Param(Args,TEXT("game")) && !FParse::Param(Args,TEXT("IngenuityReview")) &&
            !FParse::Param(Args,TEXT("IngenuityField")) && !FParse::Param(Args,TEXT("HomesteadTrial")) &&
            !FParse::Param(Args,TEXT("WayfinderReview"));
        if (Private && Manual!=Auto && Auto==FParse::Param(Args,TEXT("RenderOffscreen")) &&
            Auto==FParse::Param(Args,TEXT("unattended")) && (Auto || !FParse::Param(Args,TEXT("ForgeRestart"))))
        {
            PC->Station=MakeShared<Ingenuity::Forge::FStation>();
            if (PC->Station->Open(*PC))
            {
                UE_LOG(LogTemp,Display,TEXT("INGENUITY FORGE ready"));
                return;
            }
            PC->Station.Reset();
        }
        UE_LOG(LogTemp,Error,TEXT("INGENUITY FORGE unavailable"));
        if (Auto && FParse::Param(Args,TEXT("unattended"))) FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("INGENUITY Entry ready"));
}

bool AIngenuityPlayer::Previewing() const { return Bench && Bench->Preview; }

bool AIngenuityPlayer::InputKey(const FInputKeyEventArgs& Params)
{
#if WITH_EDITOR
    if (Station) return Station->Key(*this,Params) || Super::InputKey(Params);
#endif
    using Ingenuity::Action;
    if (!Bench || Params.Event!=IE_Pressed) return Super::InputKey(Params);
    NoticeLeft=1.5f;
    const FKey K=Params.Key;
    if (K==EKeys::B && Bench->Read().Parts==4)
    {
        Inspect=true;
        if (Draft) Draft.Reset();
        else Draft=Ingenuity::Switchboard::From(Bench->Read().Circuit);
        Notice.Reset();
        return true;
    }
    if (Draft)
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        for (int I=0;I<6;++I)
            if (K==Keys[I])
            {
                Notice=Draft->Pick(I+1) ? TEXT("") : TEXT("Terminal busy or incompatible.");
                return true;
            }
        if (K==EKeys::BackSpace) { Draft->Undo(); Notice.Reset(); }
        else if (K==EKeys::Delete) { Draft=Ingenuity::Switchboard{}; Notice.Reset(); }
        else if (K==EKeys::Escape || K==EKeys::SpaceBar)
        {
            Draft.Reset();
            if (K==EKeys::SpaceBar) Bench->Operate(Action::Brake);
        }
        else if (K==EKeys::Enter)
        {
            if (GetNetMode()==NM_Standalone && Bench->HasAuthority() && Bench->Revision<MAX_uint64 &&
                Bench->Rig.Connect(*Draft))
            {
                ++Bench->Revision;
                Bench->UpdateSchedule();
                Draft.Reset();
                Notice=TEXT("Harness fitted.");
            }
            else Notice=TEXT("Finish the circuit or clear it.");
        }
        else return Super::InputKey(Params);
        return true;
    }
    TOptional<Action> Op;
    if (K==EKeys::Enter) Op=Action::Snap;
    else if (K==EKeys::BackSpace) Op=Action::Remove;
    else if (K==EKeys::Up) Op=Action::Open;
    else if (K==EKeys::Down) Op=Action::Close;
    else if (K==EKeys::G) Op=Action::Shift;
    else if (K==EKeys::C) Op=Action::Circuit;
    else if (K==EKeys::A) Op=Action::Alternator;
    else if (K==EKeys::D) Op=Action::PumpDrive;
    else if (K==EKeys::X) Op=Action::Clutch;
    else if (K==EKeys::F) Op=Action::FloatStop;
    else if (K==EKeys::Tab) Op=Action::Select;
    else if (K==EKeys::SpaceBar) Op=Action::Brake;
    else if (K==EKeys::I) { Inspect=!Inspect; return true; }
    else if (K==EKeys::P && Bench->Read().Parts<4)
    {
        Bench->Preview=!Bench->Preview;
        Bench->Shown=-1;
        Bench->Present();
        Notice.Reset();
        return true;
    }
    else if (K==EKeys::R)
    {
        if (Bench->Read().Parts) Notice=TEXT("Pack the bed before rotating.");
        else
        {
            Orientation=(Orientation+15)%360;
            Bench->SetActorRotation(FRotator(0.,Orientation,0.));
            Notice=FString::Printf(TEXT("Mount angle   %d degrees"),Orientation);
        }
        return true;
    }
    else if (K==EKeys::Q || K==EKeys::E)
    {
        if (auto* Camera=Cast<ACameraActor>(GetViewTarget()))
        {
            Orbit=FMath::Fmod(Orbit+(K==EKeys::Q ? -10. : 10.),360.);
            const FRotator Swing(0.,Orbit,0.);
            Camera->SetActorLocationAndRotation(Swing.RotateVector(FVector(-690,-85,305)),
                Swing.RotateVector(FVector(690,157,-183)).Rotation());
        }
        return true;
    }
    else if (K==EKeys::Left || K==EKeys::Right)
    {
        if (Bench->Read().Parts) Notice=TEXT("Pack the bed before moving.");
        else
        {
            Pad=K==EKeys::Left ? -1 : 1;
            Bench->SetActorLocation({0.,Pad*21.,0.});
            Notice=Pad<0 ? TEXT("Left mount selected") : TEXT("Right mount selected");
        }
        return true;
    }
    else if (K==EKeys::K)
    {
        const bool Live=Bench->Rig.Settling();
        const bool Stored=Live ? Bench->HasAuthority() && GetNetMode()==NM_Standalone && !Bench->FieldStand &&
            !Bench->Support.IsValid() && Bench->Rig.Valid() : Bench->SavePayload(TestWorld,Checkpoint);
        if (Stored && Live) {LiveCheckpoint=Bench->Rig; Checkpoint.Reset();}
        if (Stored && !Live) LiveCheckpoint.Reset();
        if (Stored) { SavedPad=Pad; SavedOrientation=Orientation; }
        Notice=Stored ? TEXT("Session snapshot stored") : TEXT("Snapshot rejected");
        return true;
    }
    else if (K==EKeys::L)
    {
        bool Restored=false;
        if (LiveCheckpoint && Bench->HasAuthority() && GetNetMode()==NM_Standalone && !Bench->FieldStand &&
            !Bench->Support.IsValid() && LiveCheckpoint->Valid())
        {
            Bench->Rig=*LiveCheckpoint;
            Bench->Preview=false;
            Bench->Shown=-1;
            Bench->WindMps=-1.;
            ++Bench->Revision;
            Bench->UpdateSchedule();
            Restored=true;
        }
        else if (!LiveCheckpoint) Restored=Bench->RestorePayload(TestWorld,Checkpoint);
        if (Restored)
        {
            Pad=SavedPad;
            Orientation=SavedOrientation;
            Bench->SetActorRotation(FRotator(0.,Orientation,0.));
            Bench->SetActorLocation({0.,Pad*21.,0.});
        }
        Notice=Restored ? TEXT("Session snapshot restored") : TEXT("No valid snapshot");
        return true;
    }
    else return Super::InputKey(Params);

    if (Bench->Operate(*Op)) Notice=K==EKeys::SpaceBar ? TEXT("Brake set. Closing gate.") : TEXT("");
    else if (K==EKeys::BackSpace || K==EKeys::Enter) Notice=TEXT("Check stage or brake first.");
    else Notice=TEXT("Check stage, gate or mode.");
    return true;
}

void AIngenuityPlayer::PlayerTick(float Seconds)
{
    Super::PlayerTick(Seconds);
#if WITH_EDITOR
    if (Station) {Station->Tick(*this,Seconds); return;}
#endif
    if (!Notice.IsEmpty() && (NoticeLeft-=Seconds)<=0.f) Notice.Reset();
#if WITH_EDITOR
    static const bool Automated=FParse::Param(FCommandLine::Get(),TEXT("IngenuityReview")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"));
    if (Bench && Automated) Review();
#endif
}

#if WITH_EDITOR
void AIngenuityPlayer::Review()
{
    const auto& M=Bench->Read();
    auto Tap=[this](FKey K)
    {
        if (!InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f))) Failed=true;
        InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));
    };
    auto Capture=[this,&M](const TCHAR* Name)
    {
        UE_LOG(LogTemp,Display,TEXT("INGENUITY %s parts=%d mode=%d gate=%d upper_L=%.4f h_m=%.4f rad_s=%.4f cell_J=%.4f light_J=%.4f pump_L_s=%.4f saw_J=%.4f residual_J=%.10f"),
            Name,M.Parts,M.Mode,M.Gate,1000.*M.Tanks.UpperM3,M.Height,M.Speed,M.Cell.StoredJ,M.LightJ,
            M.Meter.Return.FlowM3s*1000.,M.Tool.WorkJ(),M.ResidualJ());
        if (M.AC())
        {
            const auto& Bank=M.Meter.Alternating;
            UE_LOG(LogTemp,Display,TEXT("INGENUITY ac %s hz=%.6f line_V=%.6f line_A=%.6f branch_V=%.6f load_W=%.6f kW_in=%.9f idle_dc=%d"),
                Name,Bank.Hz,Bank.LineV,Bank.LineA,Bank.BranchV,Bank.RealW,Bank.InputJ/(M.Step*1000.),int32(!M.Meter.Electric.Valid));
        }
        else if (M.Mode==Ingenuity::Centrifugal)
        {
            const auto& Pump=M.Meter.Motor;
            UE_LOG(LogTemp,Display,TEXT("INGENUITY motor V=%.6f A=%.6f Nm=%.6f rad_s=%.6f Pa=%.6f shaft_W=%.6f heat_W=%.6f rotor_W=%.9f"),
                Pump.VoltageV,Pump.CurrentA,Pump.TorqueNm,Pump.SpeedRadS,Pump.PumpPressurePa,
                Pump.Water.PumpJ/M.Step,Pump.MotorHeatJ/M.Step,Pump.KineticDeltaJ/M.Step);
        }
        else if (Frame>=1300)
            UE_LOG(LogTemp,Display,TEXT("INGENUITY board %s layout=%d volts=%.6f amps=%.6f gen_W=%.6f a_W=%.6f b_W=%.6f trip=%d unloaded=%d float=%d"),
                Name,int32(M.Circuit),M.Meter.Electric.VoltageV,M.Meter.Electric.CurrentA,
                M.Meter.Electric.GeneratedJ/M.Step,M.Meter.Board.A.LampJ/M.Step,M.Meter.Board.B.LampJ/M.Step,
                int32(M.Meter.Electric.Tripped),int32(M.Unloaded),int32(M.LowWater()));
        if (FParse::Param(FCommandLine::Get(),TEXT("IngenuityShots")) && !FScreenshotRequest::IsScreenshotRequested())
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
                (FString(TEXT("Rig-"))+Name+TEXT(".png")),false,false);
    };
    ++Frame;
    if (!M.Valid()) Failed=true;
    if (Frame>1055 && Frame<=1295)
    {
        // One observer, then two, reading the same offscreen authority.
        Ingenuity::FInspection A,B;
        A.Describe(M,Bench->WindSample());
        if (A.Rows.Num()!=28 || !A.ConnectedPorts || A.Summary.IsEmpty()) Failed=true;
        if (Frame>1175)
        {
            B.Describe(M,Bench->WindSample());
            if (A.Rows.Num()!=B.Rows.Num()) Failed=true;
            else for (int I=0;I<A.Rows.Num();++I)
                if (A.Rows[I].Value!=B.Rows[I].Value) Failed=true;
        }
    }
    if (((Frame>=20 && Frame<=1052) || (Frame>=1300 && Frame<=2450)) && Frame%2==0 &&
        FParse::Param(FCommandLine::Get(),TEXT("IngenuityMotion")) &&
        !FScreenshotRequest::IsScreenshotRequested())
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Sequence-%03d.png"),Frame),false,false);
    }
    switch (Frame)
    {
    case 15:
        if (!M.Motion.Enabled) Failed=true;
        else UE_LOG(LogTemp,Display,TEXT("INGENUITY motion active"));
        if (!Ingenuity::MountFrame(FTransform::Identity,FTransform(FVector(0,360,0))) ||
            Ingenuity::MountFrame(FTransform::Identity,FTransform::Identity) ||
            Ingenuity::MountFrame(FTransform::Identity,FTransform(FVector(0,360,20)))) Failed=true;
        if (!Ingenuity::ReviewExchange())
        {
            UE_LOG(LogTemp,Error,TEXT("INGENUITY finite port check failed"));
            Failed=true;
        }
        UE_LOG(LogTemp,Display,TEXT("INGENUITY frame step %.8f"),GetWorld()->GetDeltaSeconds());
        Tap(EKeys::Left); Tap(EKeys::P); Tap(EKeys::R);
        if (!Previewing() || M.Parts!=0 || Orientation!=15) Failed=true;
        break;
    case 25: Capture(TEXT("Preview")); break;
    case 31:
        for (int N=0;N<23;++N) Tap(EKeys::R);
        Tap(EKeys::Enter);
        if (Previewing() || M.Parts!=1 || Orientation) Failed=true;
        break;
    case 47: Tap(EKeys::Enter); break;
    case 65: Capture(TEXT("Build")); Tap(EKeys::Up); if (M.Gate) Failed=true; break;
    case 82: case 114: Tap(EKeys::Enter); break;
    case 140: Tap(EKeys::K); for (int N=0;N<4;++N) Tap(EKeys::Up); break;
    case 145:
    {
        const double Z=Bench->GateHandle->GetRelativeLocation().Z;
        if (!(Z>124. && Z<156.) || M.Motion.Flow.At(.78)!=0. ||
            FMath::Abs(Z-124.-32.*M.Aperture())>.01) Failed=true;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION gate_cm=%.6f gate_fraction=%.6f"),Z-124.,M.Aperture());
        break;
    }
    case 152: Tap(EKeys::BackSpace); if (M.Parts!=4) Failed=true; break;
    case 185: case 200: case 215: case 230: case 245: case 260:
        Capture(*FString::FromInt(Frame)); break;
    case 275:
        Capture(TEXT("Lift"));
        if (M.Height<.2 || M.Tanks.UpperM3>=.9 || M.Speed<=0.) Failed=true;
        break;
    case 510:
        Capture(TEXT("Top"));
        if (M.Height!=M.Top || M.Speed!=0. || M.Meter.ShaftW!=0. || M.Meter.Water.FlowM3s<=0.) Failed=true;
        break;
    case 511:
        Tap(EKeys::Tab);
        break;
    case 695:
        Capture(TEXT("Charge"));
        if (M.Cell.StoredJ<50.) Failed=true;
        break;
    case 696:
        for (int N=0;N<4;++N) Tap(EKeys::Down);
        Tap(EKeys::Tab);
        break;
    case 765:
        Capture(TEXT("Lamp"));
        if (M.Gate || M.LightJ<10.) Failed=true;
        break;
    case 766:
        Tap(EKeys::Tab);
        break;
    case 771:
        if (!(M.Motion.Pump.Speed>0.) || !M.Meter.Motor.ValveClosed || M.Motion.Flow.RiserCm>0.) Failed=true;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION starting_rad_s=%.6f"),M.Motion.Pump.Speed);
        break;
    case 792:
    {
        const double Cm=Bench->PumpIndicator->GetRelativeScale3D().Z*100.;
        if (!(Cm>0. && Cm<92.) || FMath::Abs(Cm-M.Motion.Flow.RiserCm)>.01) Failed=true;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION tracer_cm=%.6f rotor_J=%.6f"),Cm,M.Motion.Pump.Energy());
        break;
    }
    case 805:
        Capture(TEXT("Pump"));
        if (M.Meter.Return.FlowM3s>=0.) Failed=true;
        break;
    case 806:
        Tap(EKeys::Tab);
        break;
    case 811:
        if (M.Motion.Pump.Speed<=0. || M.Motion.Saw.Speed<=0.) Failed=true;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY MOTION coasting_rad_s=%.6f saw_rad_s=%.6f"),
            M.Motion.Pump.Speed,M.Motion.Saw.Speed);
        break;
    case 861:
        Capture(TEXT("Saw"));
        if (M.Tool.WorkJ()<=0. || M.Meter.Electric.MotorJ<=0. || M.Meter.Return.FlowM3s!=0.) Failed=true;
        break;
    case 862:
        Tap(EKeys::SpaceBar);
        break;
    case 897:
        Tap(EKeys::BackSpace);
        if (M.Parts!=3 || M.Speed!=0.) Failed=true;
        break;
    case 900:
        Tap(EKeys::L);
        if (M.Parts!=4 || M.Height!=0. || M.LightJ!=0. || M.Tanks.UpperM3!=.9) Failed=true;
        Tap(EKeys::Up);
        break;
    case 944:
        Capture(TEXT("Stall"));
        if (M.Height!=0. || M.Speed!=0. || M.Meter.Water.FlowM3s<=0.) Failed=true;
        break;
    case 945: Tap(EKeys::G); break;
    case 975:
        if (M.Height<=0.) Failed=true;
        Tap(EKeys::Up);
        break;
    case 1045:
        Capture(TEXT("LowGear"));
        if (M.Ratio!=6 || M.Height<=0.) Failed=true;
        break;
    case 1055: case 1175:
        if (Frame==1175)
        {
            HiddenJ=M.Cell.StoredJ;
            if (!Bench->IsHidden() || HiddenJ<=0. || !Bench->SavePayload(TestWorld,UnseenState)) Failed=true;
        }
        Bench->SetActorHiddenInGame(true);
        Inspect=false;
        Tap(EKeys::L);
        Tap(EKeys::Tab);
        for (int N=0;N<4;++N) Tap(EKeys::Up);
        break;
    case 1295:
    {
        TArray<uint8> Other;
        if (!Bench->IsHidden() || !Bench->SavePayload(TestWorld,Other) || UnseenState!=Other) Failed=true;
        UE_LOG(LogTemp,Display,TEXT("INGENUITY hidden one_J=%.6f two_J=%.6f matched=%d"),
            HiddenJ,M.Cell.StoredJ,int32(UnseenState==Other));
        Bench->SetActorHiddenInGame(false);
        Inspect=true;
        Tap(EKeys::C);
        Tap(EKeys::F);
        break;
    }
    case 1375:
        Capture(TEXT("Single"));
        if (!M.FloatStop || M.Circuit!=Ingenuity::Wiring::Single || M.Meter.Board.A.LampJ<=0. ||
            M.Meter.Board.B.LampJ!=0.) Failed=true;
        break;
    case 1380:
        Tap(EKeys::B);
        Tap(EKeys::BackSpace); // keep feed to lamp A, detach its return
        Tap(EKeys::Enter);
        if (!Draft || M.Circuit!=Ingenuity::Wiring::Single) Failed=true;
        Tap(EKeys::Four); Tap(EKeys::Five);
        Tap(EKeys::Six); Tap(EKeys::Two);
        break;
    case 1401:
        if (!Draft || Draft->Resolve()!=Ingenuity::Wiring::Series) Failed=true;
        Capture(TEXT("Patch"));
        break;
    case 1420: Tap(EKeys::Enter); break;
    case 1451:
        Capture(TEXT("Series"));
        if (M.Circuit!=Ingenuity::Wiring::Series || M.Meter.Board.A.LampJ<=0. ||
            M.Meter.Board.A.LampJ!=M.Meter.Board.B.LampJ) Failed=true;
        break;
    case 1460:
        Tap(EKeys::B); Tap(EKeys::Delete);
        for (const FKey& Key : {EKeys::One,EKeys::Three,EKeys::Four,EKeys::Two,
                EKeys::One,EKeys::Five,EKeys::Six,EKeys::Two}) Tap(Key);
        break;
    case 1481: Capture(TEXT("Harness")); break;
    case 1490: Tap(EKeys::Enter); break;
    case 1541:
        Capture(TEXT("Parallel"));
        if (M.Circuit!=Ingenuity::Wiring::Parallel || M.Meter.Board.B.LampJ/M.Step<35.) Failed=true;
        SavedCircuitJ=M.Cell.StoredJ;
        Tap(EKeys::K);
        if (!ReviewCheckpoint(Checkpoint,false)) Failed=true;
        break;
    case 1550: Tap(EKeys::C); break;
    case 1601:
        Capture(TEXT("Trip"));
        if (!M.Meter.Electric.Tripped || M.Meter.Electric.LoadJ!=0.) Failed=true;
        break;
    case 1610:
        if (!ReviewCheckpoint(Checkpoint,true)) Failed=true;
        Tap(EKeys::L);
        if (M.Circuit!=Ingenuity::Wiring::Parallel || M.Cell.StoredJ!=SavedCircuitJ || !M.FloatStop) Failed=true;
        Tap(EKeys::X);
        break;
    case 1661:
        Capture(TEXT("Free"));
        if (!M.Unloaded || M.Speed<=0. || M.Meter.Electric.GeneratedJ!=0. ||
            M.Cell.StoredJ>=SavedCircuitJ || M.Meter.Board.B.LampJ<=0.) Failed=true;
        break;
    case 1670: Tap(EKeys::X); break;
    case 1690: Tap(EKeys::E); break;
    case 1790: Tap(EKeys::Q); break;
    case 1841: Capture(TEXT("Running")); break;
    case 1981:
        Capture(TEXT("Float"));
        if (M.Gate || !M.LowWater() || M.Tanks.UpperM3<.6995) Failed=true;
        Tap(EKeys::Up);
        if (M.Gate) Failed=true;
        break;
    case 1986:
        if (!ReviewCheckpoint(Checkpoint,true)) Failed=true;
        Tap(EKeys::L);
        Tap(EKeys::F);
        Tap(EKeys::A);
        if (M.Mode!=Ingenuity::SinglePhase || M.FloatStop || !M.Gate) Failed=true;
        break;
    case 2161: case 2241: case 2321:
    {
        const int Bank=(Frame-2161)/80;
        const TCHAR* Names[]={TEXT("AC"),TEXT("Wye"),TEXT("Delta")};
        Capture(Names[Bank]);
        if (M.Mode!=Ingenuity::SinglePhase+Bank || !M.Meter.Alternating.Energized ||
            M.Cell.StoredJ!=SavedCircuitJ || M.Meter.Electric.Valid || M.LampW(0)<=0. ||
            ((M.LampW(2)>0.)!=(Bank>0))) Failed=true;
        break;
    }
    case 2170: case 2250: Tap(EKeys::A); break;
    case 2330:
        for (int I=0;I<4;++I) Tap(EKeys::Down);
        Tap(EKeys::D);
        break;
    case 2411:
        Capture(TEXT("Impeller"));
        if (M.Mode!=Ingenuity::Centrifugal || M.Gate || M.Cell.StoredJ>=SavedCircuitJ ||
            M.Meter.Return.FlowM3s>=0. || M.Meter.Motor.SpeedRadS<=0.) Failed=true;
        break;
    default:
        if (Frame>=2456 && !FScreenshotRequest::IsScreenshotRequested())
        {
            UE_LOG(LogTemp,Display,TEXT("INGENUITY route %s"),Failed ? TEXT("FAIL") : TEXT("PASS"));
            FPlatformMisc::RequestExitWithStatus(false,Failed ? 1 : 0);
        }
        break;
    }
}
#endif

void AIngenuityPanel::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<AIngenuityPlayer>(GetOwningPlayerController());
#if WITH_EDITOR
    if (Canvas && PC && PC->Station) {PC->Station->Draw(*this,*Canvas); return;}
#endif
    if (!Canvas || !PC || !PC->Bench || !PC->Inspect) return;
    const auto& M=PC->Bench->Read();
    const auto& R=M.Meter;
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX-340*S;
    const float Top=(Canvas->SizeY-656*S)*.5f;
    float Y=Top;
    const FLinearColor Ink(.93f,.89f,.76f),Gold(1.f,.62f,.22f),Sea(.32f,.83f,.79f),
        Muted(.54f,.65f,.65f),Night(.005f,.021f,.029f,.97f),Track(.042f,.096f,.108f);
    DrawRect(Night,X-20*S,Top-14*S,350*S,684*S);
    DrawRect(Gold,X-20*S,Top-14*S,350*S,2*S);
    auto Label=[&](const FString& Text,float Offset,FLinearColor C,float Scale=1.f)
    {
        DrawText(Text,C,X+Offset*S,Y,GEngine->GetMediumFont(),Scale*S,false);
    };
    auto Row=[&](const FString& Text,FLinearColor C,float Scale=1.f)
    {
        Label(Text,0,C,Scale);
        Y+=24*S;
    };
    auto Gauge=[&](const TCHAR* Name,double Value,double Max,const TCHAR* Unit,FLinearColor C)
    {
        Label(Name,0,Ink);
        Label(FString::Printf(TEXT("%.1f %s"),Value,Unit),225,C);
        DrawRect(Track,X+100*S,Y+7*S,110*S,5*S);
        DrawRect(C,X+100*S,Y+7*S,float(110.*FMath::Clamp(Value/Max,0.,1.))*S,5*S);
        Y+=24*S;
    };
    Row(TEXT("M I L L W O R K S"),Gold,1.25f);
    Row(TEXT("INGENUITY   /   FINITE WATER   /   SOLO"),Muted,.88f);
    Y+=6*S;
    if (PC->Draft)
    {
        const auto& Board=*PC->Draft;
        const auto Circuit=Board.Resolve();
        Row(TEXT("LANTERN SWITCHBOARD   /   24 V"),Sea);
        Row(FString::Printf(TEXT("Running    %s"),Ingenuity::ServiceLabel(M)),Ink);
        Row(FString::Printf(TEXT("Preview    %s"),Circuit ? Ingenuity::WiringLabel(*Circuit) :
            TEXT("Incomplete")),Gold);
        Y+=16*S;
        // Independent drawing of the draft. The connected load stays on
        // the old harness until Enter commits all terminals together.
        const float PinX[]={0,36,274,90,220,90,220};
        const float PinY[]={0,18,18,88,88,164,164};
        auto Lead=[&](float X1,float Y1,float X2,float Y2,FLinearColor C,float Width=2.f)
        {
            DrawLine(X+X1*S,Y+Y1*S,X+X2*S,Y+Y2*S,C,Width*S);
        };
        for (const auto& Cable : Board.Cables())
        {
            const int A=Cable.From,B=Cable.To;
            const FLinearColor C=A==1 ? Gold : A==2 ? Sea : Ink;
            if (A<=2 && B>2)
            {
                Lead(PinX[A],PinY[A],PinX[A],PinY[B],C);
                Lead(PinX[A],PinY[B],PinX[B],PinY[B],C);
            }
            else Lead(PinX[A],PinY[A],PinX[B],PinY[B],C);
        }
        for (int I=1;I<=6;++I)
        {
            const float PX=X+PinX[I]*S,PY=Y+PinY[I]*S;
            DrawRect(I==Board.Focus() ? Gold : Board.Free(I) ? Ink : Sea,PX-11*S,PY-11*S,22*S,22*S);
            DrawText(FString::FromInt(I),Night,PX-5*S,PY-9*S,GEngine->GetMediumFont(),S,false);
        }
        for (int I=0;I<3;++I)
        {
            const float PY=Y+PinY[1+2*I]*S;
            DrawRect(Track,X+115*S,PY-13*S,80*S,26*S);
            DrawText(I==0 ? TEXT("+ 24 V -") : I==1 ? TEXT("Lamp A") : TEXT("Lamp B"),
                Ink,X+126*S,PY-9*S,GEngine->GetMediumFont(),S,false);
        }
        Y+=195*S;
        Row(PC->Notice.IsEmpty() ? TEXT("1–6   Select two studs per lead") : PC->Notice,Gold);
        Row(TEXT("Backspace   Undo      Del   Clear"),Ink);
        Row(TEXT("Enter   Fit harness      B   Cancel"),Ink);
        Y+=12*S;
        Row(TEXT("WIRING GUIDE"),Sea);
        Row(TEXT("Single A     1–3    4–2"),Ink);
        Row(TEXT("Series         1–3    4–5    6–2"),Ink);
        Row(TEXT("Parallel       1–3    4–2    1–5    6–2"),Ink);
        Row(TEXT("Trip 1–2. Reset with Del then Enter."),Gold,.92f);
        Row(TEXT("No leads opens the lamp switch."),Muted,.93f);
        return;
    }
    if (M.Parts<4)
    {
        Row(FString::Printf(TEXT("%d / 4    %s"),M.Parts,NextPart[M.Parts]),Sea);
        Row(PC->Previewing() ? TEXT("Preview only     Enter to install") : TEXT("P   Preview      Enter   Install"),Gold);
        if (!M.Parts) Row(TEXT("Left / Right   Site      R   Rotate 15°"),Ink);
        else Row(TEXT("Backspace   Pack last module"),Ink);
        Row(TEXT("Q / E   Orbit      I   Hide readings"),Ink);
        Y+=10*S;
        Row(TEXT("MOUNT CONNECTIONS"),Sea);
        for (const auto& Edge : Ingenuity::Links)
        {
            const auto& A=Ingenuity::Ports[Edge[0]-1];
            const auto& B=Ingenuity::Ports[Edge[1]-1];
            const int Stage=FMath::Max(int(A.Owner),int(B.Owner));
            if (Stage>M.Parts+1 || (M.Parts==3 && Stage<3)) continue;
            Row(FString::Printf(TEXT("%02d    %s   >   %s"),A.Id,
                UTF8_TO_TCHAR(A.Label),UTF8_TO_TCHAR(B.Label)),Stage>M.Parts ? Gold : Ink,.93f);
        }
        Y+=8*S;
        Row(TEXT("Gold indicates the next connection."),Gold);
        if (!M.Parts)
        {
            Row(TEXT("Start with a high tank and a basin."),Ink);
            Row(TEXT("Fit the runner and hoist to admit flow."),Ink);
        }
        if (M.Parts<3)
        {
            if (!PC->Notice.IsEmpty()) Row(PC->Notice,Sea);
            return;
        }
        Row(TEXT("Up / Down   Gate     G   Gear"),Ink);
        Row(TEXT("Space   Brake before fitting dynamo"),Ink);
    }
    else
    {
        Row(TEXT("Up / Down   Gate      G   Gear"),Ink);
        Row(TEXT("Tab   Load      X   Clutch      C   Circuit"),Ink);
        Row(TEXT("F   Float stop      Space   Brake"),Ink);
        Row(TEXT("K / L   Save / recall     Q / E   Orbit"),Ink);
        Row(TEXT("B   Wire lamps    Backspace   Pack    I   Hide"),Ink,.9f);
        Row(TEXT("A   AC lighting     D   DC pump"),Sea);
    }
    Y+=7*S;
    Row(FString::Printf(TEXT("%s    %d:1    Gate %.0f%%"),Ingenuity::ServiceLabel(M),M.Ratio,M.Aperture()*100.),Gold,1.03f);
    Gauge(TEXT("High tank"),M.Tanks.UpperM3*1000.,1000.,TEXT("L"),Sea);
    Gauge(TEXT("Basin"),M.Tanks.LowerM3*1000.,1000.,TEXT("L"),Sea);
    Row(FString::Printf(TEXT("Head   %.3f m      %.2f kPa eq."),M.Tanks.HeadM(),9.80665*M.Tanks.HeadM()),Muted);
    if (R.Water.Valid)
        Row(FString::Printf(TEXT("Gate   %.2f L/s      %.1f W available"),R.Water.FlowM3s*1000.,R.Water.ShaftJ/M.Step),Ink);
    else Row(M.Quiet() ? TEXT("Gate   Idle") : TEXT("Sampling gate..."),Muted);
    Row(FString::Printf(TEXT("Main shaft   %.1f rpm    %.1f Nm   %.1f W"),M.Speed*30./UE_DOUBLE_PI,R.DriveNm,R.ShaftW),Ink,.95f);
    Gauge(TEXT("35 kg lift"),M.Height*100.,150.,TEXT("cm"),Gold);
    if (M.Parts==4)
    {
        Y+=9*S;
        Gauge(TEXT("Battery"),M.Cell.StoredJ,Ingenuity::BatteryCapacityJ,TEXT("J"),Gold);
        if (M.AC() && R.Alternating.Valid)
        {
            const auto& AC=R.Alternating;
            Row(FString::Printf(TEXT("RMS line    %.2f Hz    %.2f V    %.2f A"),
                AC.Hz,AC.LineV,AC.LineA),Ink);
            Row(FString::Printf(TEXT("%s    %.2f V    %.2f W each"),
                M.Mode==Ingenuity::SinglePhase ? TEXT("Outer pair") : TEXT("All three"),AC.BranchV,M.LampW(0)),Ink);
            Row(FString::Printf(TEXT("RMS model    %.1f W    %.1f VA"),AC.RealW,AC.ApparentVA),Sea);
        }
        else if ((M.Mode==Ingenuity::Centrifugal || M.Mode==Ingenuity::ReturnPump) && R.Motor.Valid)
        {
            const auto& Pump=R.Motor;
            Row(FString::Printf(TEXT("Motor    %.2f V    %.2f A    %.2f Nm"),
                Pump.VoltageV,Pump.CurrentA,Pump.TorqueNm),Ink);
            Row(FString::Printf(TEXT("Pump    %.0f rpm     %.2f kPa rise"),
                Pump.SpeedRadS*30./UE_DOUBLE_PI,Pump.PumpPressurePa*.001),Ink);
            Row(FString::Printf(TEXT("Uphill    %.3f L/s    %.1f W shaft"),-R.Return.FlowM3s*1000.,R.Return.PumpJ/M.Step),Sea);
        }
        else if (R.Electric.Valid)
        {
            Row(FString::Printf(TEXT("Dynamo   %.1f W      %.2f V    %.2f A"),
                R.Electric.GeneratedJ/M.Step,R.Electric.VoltageV,R.Electric.CurrentA),Ink);
            if (M.Mode==Ingenuity::Saw)
                Row(FString::Printf(TEXT("Saw   %.2f m    %.1f J"),M.Tool.Distance(M.Tool.Angle),M.Tool.WorkJ()),Sea);
            else
            {
                Gauge(TEXT("Lamp A"),M.LampW(0),40.,TEXT("W"),Gold);
                Gauge(TEXT("Lamp B"),M.LampW(1),40.,TEXT("W"),Gold);
            }
        }
        else Row(TEXT("Generator offline"),Muted);
        Y+=7*S;
        Row(FString::Printf(TEXT("Clutch   %s      Float   %s"),M.Unloaded ? TEXT("open") : TEXT("engaged"),
            M.FloatStop ? TEXT("700 L") : TEXT("off")),Muted);
        Row(FString::Printf(TEXT("Lift   %.1f J     Loss   %.1f J"),M.Weight*M.Height,M.LostJ),Muted);
    }
    Y=Top+598*S;
    DrawRect(Track,X-6*S,Y-5*S,322*S,52*S);
    Row(PC->Notice.IsEmpty() ? FString(Ingenuity::Diagnosis(M)) : PC->Notice,Gold,.93f);
    Row(M.Parts<4 ? TEXT("Enter   Fit the electrical module") :
        M.AC() ? TEXT("A   Single / wye / delta     DC isolated") :
        M.Mode==Ingenuity::Centrifugal ? TEXT("Check valve   /   finite battery") :
        M.Circuit==Ingenuity::Wiring::Off ? TEXT("C   Connect lamp A to the generator") :
        TEXT("C   Single / series / parallel / fault / off"),Ink,.9f);
}

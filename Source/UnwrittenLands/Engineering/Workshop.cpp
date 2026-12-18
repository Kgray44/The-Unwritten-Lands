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
#endif

namespace
{
const FGuid TestWorld(0x49474501,1,1,1);
const TCHAR* Modes[]={TEXT("Winch"),TEXT("Charge"),TEXT("Lamp"),TEXT("Return pump"),TEXT("Dry saw")};
const TCHAR* NextPart[]={TEXT("Bed and two tanks"),TEXT("Gate and turbine"),
    TEXT("Gearbox and winch"),TEXT("Generator, lamp and pump"),TEXT("Assembly complete")};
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
    auto* Bench=W->SpawnActor<AIngenuityBench>();
    if (!Bench) return;
    PC->Bench=Bench;
    Bench->StructureId=FGuid(0x42454e43,1,1,1);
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
    Sun->GetLightComponent()->SetIntensity(420.f);
    auto* Fill=W->SpawnActor<APointLight>(FVector(-230,190,300),FRotator::ZeroRotator);
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->GetLightComponent()->SetLightColor(FLinearColor(.45f,.7f,1.f));
    Fill->GetLightComponent()->SetIntensity(16000.f);
    auto* Floor=W->SpawnActor<AStaticMeshActor>(FVector(0,0,-18),FRotator::ZeroRotator);
    auto* Surface=Floor->GetStaticMeshComponent();
    Surface->SetMobility(EComponentMobility::Movable);
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Surface->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Surface->SetWorldScale3D({45,45,.2});
    if (auto* Mat=Surface->CreateDynamicMaterialInstance(0))
        Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.035f,.075f,.10f));
    UE_LOG(LogTemp,Display,TEXT("INGENUITY Entry ready"));
}

bool AIngenuityPlayer::InputKey(const FInputKeyEventArgs& Params)
{
    using Ingenuity::Action;
    if (!Bench || Params.Event!=IE_Pressed) return Super::InputKey(Params);
    NoticeLeft=1.5f;
    const FKey K=Params.Key;
    TOptional<Action> Op;
    if (K==EKeys::Enter) Op=Action::Snap;
    else if (K==EKeys::BackSpace) Op=Action::Remove;
    else if (K==EKeys::Up) Op=Action::Open;
    else if (K==EKeys::Down) Op=Action::Close;
    else if (K==EKeys::G) Op=Action::Shift;
    else if (K==EKeys::Tab) Op=Action::Select;
    else if (K==EKeys::SpaceBar) Op=Action::Brake;
    else if (K==EKeys::I) { Inspect=!Inspect; return true; }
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
        const bool Stored=Bench->SavePayload(TestWorld,Checkpoint);
        if (Stored) SavedPad=Pad;
        Notice=Stored ? TEXT("Session snapshot stored") : TEXT("Snapshot rejected");
        return true;
    }
    else if (K==EKeys::L)
    {
        const bool Restored=Bench->RestorePayload(TestWorld,Checkpoint);
        if (Restored)
        {
            Pad=SavedPad;
            Bench->SetActorLocation({0.,Pad*21.,0.});
        }
        Notice=Restored ? TEXT("Session snapshot restored") : TEXT("No valid snapshot");
        return true;
    }
    else return Super::InputKey(Params);

    if (Bench->Operate(*Op)) Notice=K==EKeys::SpaceBar ? TEXT("Brake set. Gate shut.") : TEXT("");
    else if (K==EKeys::BackSpace || K==EKeys::Enter) Notice=TEXT("Check stage or brake first.");
    else Notice=TEXT("Check stage, gate or mode.");
    return true;
}

void AIngenuityPlayer::PlayerTick(float Seconds)
{
    Super::PlayerTick(Seconds);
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
        if (A.Rows.Num()!=19) Failed=true;
        if (Frame>1175)
        {
            B.Describe(M,Bench->WindSample());
            if (A.Rows.Num()!=B.Rows.Num()) Failed=true;
            else for (int I=0;I<A.Rows.Num();++I)
                if (A.Rows[I].Value!=B.Rows[I].Value) Failed=true;
        }
    }
    if (Frame>=20 && Frame<=1052 && Frame%4==0 &&
        FParse::Param(FCommandLine::Get(),TEXT("IngenuityMotion")) &&
        !FScreenshotRequest::IsScreenshotRequested())
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Sequence-%03d.png"),Frame),false,false);
    }
    switch (Frame)
    {
    case 15:
        if (!Ingenuity::MountFrame(FTransform::Identity,FTransform(FVector(0,360,0))) ||
            Ingenuity::MountFrame(FTransform::Identity,FTransform::Identity) ||
            Ingenuity::MountFrame(FTransform::Identity,FTransform(FVector(0,360,20)))) Failed=true;
        if (!Ingenuity::ReviewExchange())
        {
            UE_LOG(LogTemp,Error,TEXT("INGENUITY finite port check failed"));
            Failed=true;
        }
        UE_LOG(LogTemp,Display,TEXT("INGENUITY frame step %.8f"),GetWorld()->GetDeltaSeconds());
        Tap(EKeys::Left); Tap(EKeys::Enter); break;
    case 47: Tap(EKeys::Enter); break;
    case 65: Capture(TEXT("Build")); Tap(EKeys::Up); if (M.Gate) Failed=true; break;
    case 82: case 114: Tap(EKeys::Enter); break;
    case 140: Tap(EKeys::K); for (int N=0;N<4;++N) Tap(EKeys::Up); break;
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
    case 805:
        Capture(TEXT("Pump"));
        if (M.Meter.Return.FlowM3s>=0.) Failed=true;
        break;
    case 806:
        Tap(EKeys::Tab);
        break;
    case 861:
        Capture(TEXT("Saw"));
        if (M.Tool.WorkJ()<=0. || M.Meter.Electric.MotorJ<=0. || M.Meter.Return.FlowM3s!=0.) Failed=true;
        break;
    case 874:
        Tap(EKeys::SpaceBar);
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
        UE_LOG(LogTemp,Display,TEXT("INGENUITY route %s"),Failed ? TEXT("FAIL") : TEXT("PASS"));
        FPlatformMisc::RequestExitWithStatus(false,Failed ? 1 : 0);
        break;
    }
    }
}
#endif

void AIngenuityPanel::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<AIngenuityPlayer>(GetOwningPlayerController());
    if (!Canvas || !PC || !PC->Bench || !PC->Inspect) return;
    const auto& M=PC->Bench->Read();
    const auto& R=M.Meter;
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X=Canvas->SizeX-354*S;
    float Y=(Canvas->SizeY-642*S)*.5f;
    const FLinearColor Ink(.93f,.89f,.76f),Gold(1.f,.60f,.19f),Sea(.37f,.83f,.84f);
    DrawRect(FLinearColor(.008f,.021f,.03f,.96f),X-18*S,Y-10*S,352*S,661*S);
    auto Row=[&](const FString& Label,FLinearColor Color,float Scale=1.f)
    {
        DrawText(Label,Color,X,Y,GEngine->GetMediumFont(),Scale*S,false);
        Y+=26*S;
    };
    Row(TEXT("INGENUITY    /    01"),Gold,1.3f);
    Y+=9*S;
    Row(TEXT("Finite water fixture   /   solo"),Sea);
    Row(FString::Printf(TEXT("%d / 4    %s"),M.Parts,NextPart[M.Parts]),Ink);
    Row(!M.Parts ? TEXT("Left / Right   Mount     Enter   Place") :
        M.Parts<4 ? TEXT("Enter   Fit next     Backspace   Pack") : TEXT("Backspace   Pack last module"),Ink);
    Row(TEXT("Up / Down   Gate     G   Gear"),Ink);
    Row(TEXT("Tab   Service     Space   Brake"),Ink);
    Row(TEXT("K / L   Store / recall    I   Hide"),Ink);
    FString Hint=PC->Notice;
    if (Hint.IsEmpty() && M.Parts<4)
    {
        const int Sockets[]={0,2,6,8};
        const auto& Next=Ingenuity::Ports[Sockets[M.Parts]];
        Hint=FString::Printf(TEXT("Next    %02d   %s"),Next.Id,UTF8_TO_TCHAR(Next.Label));
    }
    Row(Hint,Gold);
    if (M.Parts<4)
    {
        Row(TEXT("CONNECTIONS"),Sea);
        for (const auto& Edge : Ingenuity::Links)
        {
            const auto& A=Ingenuity::Ports[Edge[0]-1];
            const auto& B=Ingenuity::Ports[Edge[1]-1];
            const int Stage=FMath::Max(int(A.Owner),int(B.Owner));
            if (Stage>M.Parts+1) continue;
            Row(FString::Printf(TEXT("%s   %s   >   %s"),Stage>M.Parts ? TEXT("+") : TEXT("ok"),
                UTF8_TO_TCHAR(A.Label),UTF8_TO_TCHAR(B.Label)),Stage>M.Parts ? Gold : Ink,.9f);
        }
    }
    if (M.Parts<1) return;
    if (M.Parts>=3)
        Row(FString::Printf(TEXT("%s     %d:1    Gate %d%%"),Modes[M.Mode],M.Ratio,M.Gate*25),Gold,1.08f);
    Row(FString::Printf(TEXT("Tanks     %.1f  /  %.1f L"),M.Tanks.UpperM3*1000.,M.Tanks.LowerM3*1000.),Sea);
    Row(FString::Printf(TEXT("Head     %.3f m   /   %.2f kPa eq."),M.Tanks.HeadM(),9.80665*M.Tanks.HeadM()),Ink);
    if (M.Parts<3) { Row(TEXT("Connect shaft to admit flow."),Gold); return; }
    if (R.Water.Valid)
    {
        Row(FString::Printf(TEXT("Flow     %.2f L/s     %.2f m/s"),1000.*R.Water.FlowM3s,R.Water.VelocityMs),Ink);
        Row(FString::Printf(TEXT("Runner     %.1f W available"),R.Water.ShaftJ/M.Step),Ink);
        Row(FString::Printf(TEXT("Shaft     %.1f rpm     %.1f Nm"),M.Speed*60./(2.*UE_DOUBLE_PI),R.DriveNm),Ink);
        Row(FString::Printf(TEXT("Drive     %.1f W"),R.ShaftW),Ink);
    }
    else
    {
        Row(M.Quiet() ? TEXT("Drive idle") : TEXT("Reading drive..."),Ink);
        Y+=78*S;
    }
    Row(FString::Printf(TEXT("35 kg     %.3f m     %.1f J"),M.Height,M.Weight*M.Height),Sea);
    if (M.Parts<4)
    {
        Row(M.Gate && !M.Speed ? TEXT("Try G for low range.") : TEXT("Brake before fitting the generator."),Gold);
        return;
    }
    Row(FString::Printf(TEXT("Cell     %.1f / 1200 J"),M.Cell.StoredJ),Sea);
    if (R.Electric.Valid)
    {
        Row(FString::Printf(TEXT("Load     %.2f V     %.2f A"),R.Electric.VoltageV,R.Electric.CurrentA),Ink);
        Row(FString::Printf(TEXT("Lamp     %.1f W     %.1f J"),R.Electric.LampJ/M.Step,M.LightJ),Ink);
    }
    else
    {
        Row(TEXT("Load     offline"),Ink);
        Row(FString::Printf(TEXT("Lamp energy    %.1f J"),M.LightJ),Ink);
    }
    if (M.Mode==Ingenuity::Saw)
        Row(FString::Printf(TEXT("Saw     %.2f m    %.1f J"),M.Tool.Distance(M.Tool.Angle),M.Tool.WorkJ()),Gold);
    else if (R.Return.Valid) Row(FString::Printf(TEXT("Return     %.2f L/s"),1000.*R.Return.FlowM3s),Ink);
    else Row(TEXT("Return     offline"),Ink);
    Row(FString::Printf(TEXT("Losses     %.1f J"),M.LostJ),Ink);
    Row(TEXT("Modeled SI   /   wind unavailable"),Sea);
    if (M.Tanks.UpperM3<1.e-9) Row(TEXT("Tank empty. No hydraulic drive."),Gold);
    else if (M.Mode==Ingenuity::Lift && M.Height>=M.Top) Row(TEXT("At top. Close gate or charge."),Gold);
    else if (M.Gate && !M.Speed && R.Water.Valid) Row(M.Mode==Ingenuity::Lift ? TEXT("Stall. Try more flow or G.") :
        TEXT("Stall. Open the gate further."),Gold);
    else if (!M.Gate && M.Cell.StoredJ<=0. && M.Mode>=Ingenuity::Lamp)
        Row(TEXT("No charge. Open the gate."),Gold);
}

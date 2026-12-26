#include "Horizon.h"
#include "Equipment/FieldCamera.h"
#include "Kestrel/KestrelPractice.h"
#include "GameFramework/Pawn.h"
#include "UI/WayfinderPreferences.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

void AHorizonController::ShowControls()
{
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD()))
    {
        Overlay->CleanView=false;
        Overlay->GuideOpen=!Overlay->GuideOpen;
    }
}

void AWaymarkHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || CleanView || CaptureFrame==GFrameCounter || !FSlateApplication::IsInitialized()) return;
    const float W=Canvas->ClipX, H=Canvas->ClipY;
    if (W<240 || H<160) return;
    if (ShowGusts) DrawGusts();
    auto* PC=Cast<AHorizonController>(GetOwningPlayerController());
    if (!PC || !PC->GetLocalPlayer()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool Intro=Caption.IsEmpty();
    const double Remaining=(Intro ? 7. : HideAt)-Now;
    Kestrel::Readout Flight;
    if(!GuideOpen&&!PC->IsPaused()&&PC->GetPawn()&&PC->GetViewTarget()==PC->GetPawn())
        if(const auto* Rig=PC->GetPawn()->FindComponentByClass<UKestrelPractice>())Flight=Rig->FieldReadout();
    const bool FlightVisible=Flight.Mode!=Kestrel::ReadoutMode::Hidden;
    if (!GuideOpen && !FlightVisible && Remaining<=0.) return;
    // Leave the first grip visible. The explicit guide and notifications still work.
    if (!GuideOpen && Intro && PC->GetPawn())
    {
        const auto* Kit=PC->GetPawn()->FindComponentByClass<UFieldCamera>();
        if (Kit && Kit->CameraPhase()!=0) return;
    }
    const auto* User=PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>();
    const auto Style=User ? User->Options : FWayfinderOptions{};
    const float Fade=GuideOpen || FlightVisible || Style.ReducedMotion ? 1.f : FMath::Clamp(float(Remaining*3.),0.f,1.f);
    const auto Sea=Style.HighContrast ? FLinearColor::Black : FLinearColor::FromSRGBColor(FColor(13,32,40));
    const auto Ink=Style.HighContrast ? FLinearColor::White : FLinearColor::FromSRGBColor(FColor(251,244,224));
    const auto Gold=FLinearColor::FromSRGBColor(FColor(234,199,138));
    const auto Mist=FLinearColor::FromSRGBColor(FColor(179,209,206));
    const float Scale=FMath::Clamp(H/935.f,1.f,2.4f)*Style.Scale*.01f;
    const float S=FMath::Min3(Scale,W/620.f,H/(GuideOpen ? 560.f : 165.f));
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    auto Font=[&](float Size,bool Bold){
        return FCoreStyle::GetDefaultFontStyle(Bold ? TEXT("Bold") : TEXT("Regular"),FMath::Max(6,FMath::RoundToInt(Size*S)));
    };
    auto Width=[&](const FString& Str,float Points,bool Bold=false){
        return float(Measure->Measure(Str,Font(Points,Bold)).X)/S;
    };
    float X=0,Y=0;
    auto Box=[&](float A,float B,float DX,float DY,FLinearColor C,float Alpha=1.f){
        C.A=Alpha*Fade;
        DrawRect(C,X+A*S,Y+B*S,DX*S,DY*S);
    };
    auto Text=[&](const FString& Str,float A,float B,float Points,FLinearColor C,bool Bold=false){
        C.A=Fade;
        FCanvasTextItem T(FVector2D(FMath::RoundToFloat(X+A*S),FMath::RoundToFloat(Y+B*S)),
                          FText::FromString(Str),Font(Points,Bold),C);
        // Canvas checks the UFont cache even when using an explicit Slate face.
        T.Font=GEngine->GetMediumFont();
        Canvas->DrawItem(T);
    };
    auto Frame=[&](float DX,float DY){
        Box(2,4,DX,DY,FLinearColor::Black,.16f);
        Box(0,0,DX,DY,Sea,Style.HighContrast ? 1.f : .94f);
        Box(0,0,DX,1,Gold,.42f);
        Box(0,0,3,DY,Gold);
    };
    auto Cap=[&](const FString& Label,float A,float B){
        const float L=Width(Label,11,true), DX=FMath::Max(29.f,L+16.f);
        Box(A,B,DX,24,Gold,.29f);
        Box(A+1,B+1,DX-2,22,Sea,.92f);
        Text(Label,A+(DX-L)*.5f,B+3,11,Gold,true);
        return DX;
    };
    auto Key=[&](FKey K){return PC->KeyLabel(K);};
    if (GuideOpen)
    {
        const bool Faces=FParse::Param(FCommandLine::Get(),TEXT("FiveFaces"));
        const bool Solo=PC->GetNetMode()==NM_Standalone;
        X=24*S;
        Y=H-450*S;
        if (ShowGusts && Y<180*S) X=W-516*S;
        Frame(492,422);
        Text(TEXT("W I N D W A R D     /     0 1"),24,17,10,Gold,true);
        Text(TEXT("Field guide"),23,38,24,Ink,true);
        const FString CloseKey=Key(EKeys::H);
        Cap(CloseKey,410-FMath::Max(29.f,Width(CloseKey,11,true)+16.f),35);
        Text(TEXT("Close"),424,38,11,Mist);
        Box(24,90,444,1,Mist,.27f);
        auto Row=[&](int Col,int Index,FString Keys,const TCHAR* Label){
            const float A=24+Col*231, B=134+Index*33;
            const float DX=Cap(Keys,A,B);
            Text(Label,A+DX+10,B+2,12,Ink);
        };
        Text(TEXT("T R A V E L"),24,104,10,Mist,true);
        Text(Faces ? TEXT("F I V E   F A C E S") : TEXT("F I E L D   T O O L S"),255,104,10,Mist,true);
        Row(0,0,Key(EKeys::W)+TEXT(" ")+Key(EKeys::A)+TEXT(" ")+Key(EKeys::S)+TEXT(" ")+Key(EKeys::D),TEXT("Move"));
        Row(0,1,Key(EKeys::LeftShift),TEXT("Sprint"));
        Row(0,2,Key(EKeys::SpaceBar),TEXT("Jump"));
        Row(0,3,Key(EKeys::V),TEXT("Perspective"));
        Row(0,4,Key(EKeys::RightMouseButton),TEXT("Hold to inspect"));
        Row(0,5,Key(EKeys::O),TEXT("Photograph"));
        Row(0,6,Key(EKeys::C),TEXT("Toggle crouch"));
        if (PC->FieldTrial()) Row(1,6,Key(EKeys::B),TEXT("Field camera"));
        Row(1,0,Key(EKeys::P),TEXT("Clean view"));
        Row(1,1,Key(EKeys::J),TEXT("Gust display"));
        if (Faces)
        {
            Row(1,2,Key(EKeys::Period),TEXT("Next view"));
            Row(1,3,Key(EKeys::Comma),TEXT("Crosswind"));
            Row(1,4,Key(EKeys::Y),TEXT("Calm / restore"));
            Row(1,5,Key(EKeys::R),TEXT("Rain"));
        }
        else if (Solo)
        {
            Row(1,2,Key(EKeys::K),TEXT("Save here"));
            Row(1,3,Key(EKeys::L),TEXT("Continue"));
            Row(1,4,Key(EKeys::F5),TEXT("Earlier save"));
            Row(1,5,Key(EKeys::N),TEXT("New island"));
        }
        else
        {
            Row(1,2,Key(EKeys::Zero),TEXT("Graphics"));
            if (PC->HasAuthority())
            {
                Row(1,3,Key(EKeys::Y),TEXT("Wind"));
                Row(1,4,Key(EKeys::R),TEXT("Rain"));
                Row(1,5,Key(EKeys::T),TEXT("Daylight"));
            }
        }
        Box(24,370,444,1,Mist,.27f);
        Cap(TEXT("F10"),24,383);
        Text(TEXT("Settings    /    Keybinds"),79,385,12,Mist);
        return;
    }
    if(FlightVisible)
    {
        using Kestrel::ReadoutMode;
        const bool Ground=Flight.Mode==ReadoutMode::Ground;
        const bool GroundArmed=Flight.Mode==ReadoutMode::GroundArmed;
        const bool Ready=Flight.Mode==ReadoutMode::Ready;
        const bool Folding=Flight.Mode==ReadoutMode::Folding;
        const bool Flying=Flight.Mode==ReadoutMode::Flying||Flight.Mode==ReadoutMode::Opening;
        const FString State=Ground?TEXT("SPARROW  /  Packed"):GroundArmed?TEXT("SPARROW  /  Ready on next jump"):Ready?TEXT("SPARROW  /  Ready to deploy"):
            Folding?TEXT("SPARROW  /  Folding"):Flight.Mode==ReadoutMode::Opening?TEXT("SPARROW  /  Opening"):Flight.Flaring?TEXT("SPARROW  /  Landing flare"):TEXT("SPARROW  /  In flight");
        const bool Mouse=User&&User->GliderMouseSteering;
        const FString Cue=Ground?FString::Printf(TEXT("%s / LMB  Arm next jump  |  %s  Stow"),*Key(EKeys::F4),*Key(EKeys::F3)):GroundArmed?FString::Printf(TEXT("Jump into clear air  |  Release %s at liftoff"),*Key(EKeys::W)):Ready?FString::Printf(TEXT("%s / LMB  Deploy"),*Key(EKeys::F4)):
            Folding?TEXT("Returning to packed position") : Flight.FlareReady?(Mouse?FString(TEXT("Look up to flare before touchdown")):FString::Printf(TEXT("Hold %s to flare before touchdown"),*Key(EKeys::S))):
            Mouse?FString::Printf(TEXT("%s / LMB  Fold  |  Mouse  Steer and flap"),*Key(EKeys::F4)):FString::Printf(TEXT("%s / LMB Fold  |  %s Dive / %s Raise  |  %s/%s Bank"),*Key(EKeys::F4),*Key(EKeys::W),*Key(EKeys::S),*Key(EKeys::A),*Key(EKeys::D));
        // Convert presentation only. FlightReadout and stall/physics remain canonical SI.
        const auto Measures=User?User->Measurements():CompassNative::Measurement::Profile{};
        const auto Quantity=[](const std::string& V){return FString(UTF8_TO_TCHAR(V.c_str()));};
        const FString Values=Flying?FString::Printf(TEXT("%s airspeed    |    %s vertical    |    %s lift"),
            *Quantity(Measures.FlightSpeedText(Flight.AirspeedMs)),*Quantity(Measures.VerticalText(Flight.VerticalMs)),
            *Quantity(Measures.LiftText(Flight.LiftN))):
            Folding?FString::Printf(TEXT("%d%% open"),Flight.Percent):TEXT("");
        const FString Vario=Flying&&User&&User->ShowGliderVario?(Flight.VarioValid?
            FString::Printf(TEXT("Climb %+.1f m/s  |  Energy %+.1f  |  Air %s"),Flight.SmoothedClimbMs,Flight.EnergyClimbMs,
                Flight.AirVerticalAvailable?*FString::Printf(TEXT("%+.1f m/s (model)"),Flight.LocalAirVerticalMs):TEXT("unavailable")):TEXT("Variometer settling")):TEXT("");
        const float DX=FMath::Max(300.f,FMath::Max(Width(Vario,12),FMath::Max3(Width(State,13,true),Width(Cue,12),Width(Values,12)))+54.f);
        const float BaseDY=Values.IsEmpty()?70.f:Vario.IsEmpty()?95.f:119.f;
        const bool StallShown=Flight.Mode==ReadoutMode::Flying&&Flight.Stall.Valid;
        const float DY=BaseDY+(StallShown?37.f:0.f);
        X=(W-DX*S)*.5f;Y=H-(DY+28)*S;
        Frame(DX,DY);Text(State,26,12,13,Gold,true);
        Text(Cue,26,36,12,Ink);
        if(!Values.IsEmpty())Text(Values,26,61,12,Mist);
        if(!Vario.IsEmpty())Text(Vario,26,85,12,Ink);
        if(StallShown){
            const float Risk=FMath::Clamp(float(Flight.Stall.Risk),0.f,1.f);
            const auto Green=FLinearColor::FromSRGBColor(FColor(94,204,130));
            const auto Amber=FLinearColor::FromSRGBColor(FColor(240,191,78));
            const auto Red=FLinearColor::FromSRGBColor(FColor(238,84,79));
            const auto Status=Flight.Stall.Stalled?Red:Risk>.67f?Amber:Green;
            const FString Label=Flight.Stall.Stalled?TEXT("STALL"):Risk>.67f?TEXT("LOW LIFT RESERVE"):TEXT("STALL MARGIN");
            Text(Label,26,BaseDY-1,10,Status,true);
            const FString Limit=FString::Printf(TEXT("Limit %.1f m/s"),Flight.Stall.LimitMs);
            Text(Limit,DX-26-Width(Limit,10),BaseDY-1,10,Mist);
            const float BarW=DX-52.f,BarY=BaseDY+15;
            for(int32 I=0;I<48;++I){
                const float T=float(I)/47.f;
                const auto C=T<.62f?FMath::Lerp(Green,Amber,T/.62f):FMath::Lerp(Amber,Red,(T-.62f)/.38f);
                Box(26+BarW*float(I)/48.f,BarY,BarW/48.f+.2f,6,C,.9f);
            }
            const float Marker=26+Risk*BarW;
            Box(Marker-2,BarY-3,4,12,Status);
            Box(Marker-1,BarY-2,2,10,Ink);
        }
        return;
    }
    if (Intro)
    {
        const float DX=520;
        X=(W-DX*S)*.5f;
        Y=H-96*S;
        Frame(DX,60);
        auto Hint=[&](FKey K,float A,const TCHAR* Name){
            const float L=Cap(Key(K),A,18);
            Text(Name,A+L+9,20,12,Ink);
        };
        Hint(EKeys::LeftShift,19,TEXT("Sprint"));
        Hint(EKeys::V,156,TEXT("View"));
        Hint(EKeys::H,257,TEXT("Field guide"));
        Hint(EKeys::F10,408,TEXT("Menu"));
        return;
    }
    FString Top, Bottom;
    if (!Caption.Split(TEXT("\n"),&Top,&Bottom)) Top=Caption;
    const float DX=FMath::Max(Width(Top,13,true),Width(Bottom,12))+54;
    const float DY=Bottom.IsEmpty() ? 52.f : 77.f;
    X=(W-DX*S)*.5f;
    Y=H-(DY+32)*S;
    Frame(DX,DY);
    Text(Top,27,14,13,Ink,true);
    if (!Bottom.IsEmpty()) Text(Bottom,27,42,12,Mist);
}

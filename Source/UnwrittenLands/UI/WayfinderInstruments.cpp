#include "WayfinderHUD.h"
#include "../Atmosphere/LivingField.h"
#include "WayfinderII/GrappleHint.h"
#include "WayfinderMenu.h"
#include "WayfinderPreferences.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "UnrealClient.h"

namespace Wayfinder
{
FString MeasurementText(const std::string& Value){return UTF8_TO_TCHAR(Value.c_str());}
// Instrument bearings use the island's +X as north, increasing toward +Y.
FString Bearing(double Yaw)
{
    const int32 Degree = FMath::RoundToInt(FRotator::ClampAxis(Yaw)) % 360;
    const TCHAR* Points[] = {TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
    return FString::Printf(TEXT("%03d° %s"), Degree, Points[((Degree+22)/45)%8]);
}
}

void AWayfinderHUD::SampleField()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Wayfinder_Sample);
    Readings.Reset();
    HasWind = false;
    const auto* PC = Session->PC.Get();
    const auto* Island = Session->Island();
    if (!PC || !Island || !Island->Ready || !PC->PlayerCameraManager) return;
    const auto* Camera = PC->PlayerCameraManager.Get();
    const double Heading = Camera->GetCameraRotation().Yaw;
    const bool Walking = PC->GetPawn() && PC->GetViewTarget() == PC->GetPawn();
    const FVector Here = Walking ? PC->GetPawn()->GetActorLocation() : Camera->GetCameraLocation();
    const auto Sample = Island->SampleEnvironment(Here);
    if (!Sample.bValid || !FMath::IsFinite(Sample.FloorZ) || Sample.Wind.ContainsNaN())
    {
        Readings.Add(TEXT("Outside survey range"));
        return;
    }
    const double Time = Sample.ServerSeconds;
    const double Speed = Sample.Wind.Size();
    const double SeaZ = Island->GetActorLocation().Z;
    const double Floor = (Sample.FloorZ-SeaZ)*.01;
    const auto& Measures=Session->Preferences->Measurements();
    Readings.Add(FString::Printf(TEXT("%s     /     Ground %s"), *Wayfinder::Bearing(Heading),
        *Wayfinder::MeasurementText(Measures.DistanceText(Floor,1,true))));
    if (Session->Preferences->Options.Mode == EWayfinderMode::Explorer) return;
    const FVector2D Toward = Sample.Wind.GetSafeNormal();
    HasWind = Speed > .01;
    const double Travel = FMath::Atan2(Toward.Y, Toward.X);
    WindAngle = Travel - FMath::DegreesToRadians(Heading);
    Readings.Add(HasWind ? FString::Printf(TEXT("Mean %s   to %s"), *Wayfinder::MeasurementText(Measures.FieldSpeedText(Speed,1)),
        *Wayfinder::Bearing(FMath::RadiansToDegrees(Travel))) : TEXT("Calm"));
    if (HasWind)
    {
        const FVector Step = FVector(Toward, 0.) * 1500.;
        GustLevels = FVector(Island->GustAt(Here-Step,Time), Sample.Gust, Island->GustAt(Here+Step,Time));
    }
    else GustLevels = FVector::ZeroVector;
    const auto Air=Island->SampleAtmosphere(Here,Sample);
    if(Air.Valid&&Air.TerrainAvailable)
        Readings.Add(FString::Printf(TEXT("Air model %+.1f m/s up | %.0f%% exposure"),Air.Wind.z,Air.Exposure*100.));
    else Readings.Add(TEXT("Local vertical air unavailable"));
    Readings.Add(FString::Printf(TEXT("Rain %.0f%%    Wetness %.0f%%"), Sample.Rain*100., Sample.Wetness*100.));
    Readings.Add(FString::Printf(TEXT("Swell gain %.2f    /    %s"), Island->SwellAt(Time),
        Walking ? TEXT("Walker") : TEXT("Camera")));
    if (Sample.Water.IsCreek)
        Readings.Add(FString::Printf(TEXT("Creek %s    Depth %s"),
            *Wayfinder::MeasurementText(Measures.FieldSpeedText(Sample.Water.ParticleVelocity.Size2D()*.01,2)),
            *Wayfinder::MeasurementText(Measures.SmallDepthText(Sample.Water.MeanDepth))));
    else if (Sample.Water.Valid)
        Readings.Add(FString::Printf(TEXT("Sea %s   Mean depth %s"),
            *Wayfinder::MeasurementText(Measures.DistanceText((Sample.Water.SurfaceZ-SeaZ)*.01,2,true)),
            *Wayfinder::MeasurementText(Measures.DistanceText(Sample.Water.MeanDepth*.01,2))));
    else if (Floor < 0.) Readings.Add(TEXT("Surface unavailable"));
}

// Live feet altitude uses the same mean-sea-level datum as the field survey.
void AWayfinderHUD::DrawAltitude(const AIsland& Land)
{
    if (!Canvas || !GEngine || CleanView || CaptureFrame==GFrameCounter ||
        Canvas->ClipX<320 || Canvas->ClipY<240 || !Session ||
        !Session->PC.IsValid() || !Session->Preferences.IsValid() ||
        (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())) return;
    auto* PC=Session->PC.Get();
    const auto* Walker=PC->GetCharacter();
    if (!Walker || !Walker->GetCapsuleComponent() || PC->GetViewTarget()!=Walker) return;
    const double Metres=(Walker->GetActorLocation().Z-Land.GetActorLocation().Z-
        Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())*.01;
    if (!FMath::IsFinite(Metres)) return;
    const auto& Style=Session->Preferences->Options;
    const float S=FMath::Min3(FMath::Clamp(Canvas->ClipY/900.f,1.f,2.f)*Style.Scale*.01f,
        Canvas->ClipX/420.f,Canvas->ClipY/240.f);
    const FString Value=Wayfinder::MeasurementText(Session->Preferences->Measurements().AltitudeText(Metres));
    const auto Font=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),FMath::Max(8,FMath::RoundToInt(12.f*S)));
    const float DX=216.f*S,X=(Canvas->ClipX-DX)*.5f,Y=20.f*S;
    const auto Ink=Style.HighContrast?FLinearColor::White:Paper;
    auto Background=Style.HighContrast?FLinearColor::Black:SlateSea;
    Background.A=Style.HighContrast?1.f:.94f;
    DrawRect(Background,X,Y,DX,51.f*S);
    DrawRect(Brass,X,Y,DX,S);
    const auto Draw=[&](const FString& Label,float Line,const FSlateFontInfo& Face,FLinearColor Color){
        FCanvasTextItem Item(FVector2D(X+13.f*S,Y+Line*S),FText::FromString(Label),Face,Color);
        Item.Font=GEngine->GetMediumFont();
        Canvas->DrawItem(Item);
    };
    Draw(TEXT("A L T I T U D E"),5.f,FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),FMath::Max(7,FMath::RoundToInt(8.f*S))),Brass);
    Draw(Value,24.f,Font,Ink);
#if UE_BUILD_DEVELOPMENT
    LastAltitudeM=Metres;
    LastAltitudeFrame=GFrameCounter;
#endif
}

void AWayfinderHUD::DrawInstruments()
{
    if (GuideOpen || !Canvas || !GEngine || !Session->PC.IsValid() || !Session->Preferences.IsValid() ||
        Canvas->ClipX < 320 || Canvas->ClipY < 240 ||
        (FScreenshotRequest::IsScreenshotRequested() && !FScreenshotRequest::ShouldShowUI())) return;
    const auto& Style = Session->Preferences->Options;
    const float W = Canvas->ClipX, H = Canvas->ClipY;
    WayfinderII::DrawGrappleHint(*this,*Canvas);
    bool Seated=false;
    if (Session->PC->GrappleSight(Seated) && !IsFieldMenuOpen() && !IsGestureWheelOpen())
    {
        const float U=FMath::Clamp(H/720.f,1.f,2.f);
        for (const float Sign : {-1.f,1.f})
        {
            const float X=W*.5f+Sign*U*(Seated ? 2.f : 5.f);
            const float Y=H*.5f;
            const float Outer=X+Sign*4.f*U;
            DrawLine(X,Y,Outer,Y,FLinearColor(.015f,.01f,.008f,.85f),3.5f*U);
            DrawLine(X,Y,Outer,Y,FLinearColor(1.f,.87f,.58f),1.5f*U);
            if (Seated) DrawLine(X,Y-3.f*U,X,Y+3.f*U,FLinearColor::White,1.5f*U);
        }
    }
    if (Style.Grid && !Session->PC->GrappleInHand() && Session->PC->IsInputKeyDown(EKeys::RightMouseButton))
    {
        for (int32 I : {1,2})
        {
            const float X = W * I / 3, Y = H * I / 3;
            DrawLine(X,0,X,H,FLinearColor(1,1,1,.45f));
            DrawLine(0,Y,W,Y,FLinearColor(1,1,1,.45f));
        }
    }
    if (Style.Mode == EWayfinderMode::Immersive) return;
    TRACE_CPUPROFILER_EVENT_SCOPE(Wayfinder_InstrumentPaint);
    const double Now = GetWorld()->GetRealTimeSeconds();
    if (Now >= NextSample)
    {
        NextSample = Now + .15;
        SampleField();
    }
    if (Readings.IsEmpty()) return;
    const bool Bars = Readings.Num() > 1;
    const float S = FMath::Min3(FMath::Clamp(H/840.f,1.f,2.f)*Style.Scale/100.f, W/(ShowGusts ? 640.f : 360.f), H/440.f);
    const float Left = W-308*S, Top = 22*S;
    const auto Ink = Style.HighContrast ? FLinearColor::White : Paper;
    auto Background = Style.HighContrast ? FLinearColor::Black : SlateSea;
    Background.A = Style.HighContrast ? 1.f : .94f;
    const auto Type = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(7,FMath::RoundToInt(10.5f*S)));
    const auto Small = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(6,FMath::RoundToInt(8.5f*S)));
    auto Label = [this](const FString& Text, FLinearColor Color, float X, float Y, const FSlateFontInfo& Font){
        FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X), FMath::RoundToFloat(Y)),FText::FromString(Text),Font,Color);
        Item.Font = GEngine->GetMediumFont();
        Canvas->DrawItem(Item);
    };
    const float Height = 20.f+Readings.Num()*23.f+(Bars ? 46.f : 0.f);
    DrawRect(Background,Left,Top,286*S,Height*S);
    DrawRect(Brass,Left,Top,2*S,Height*S);
    for (int32 I=0; I<Readings.Num(); ++I)
        Label(Readings[I], I ? Ink : Brass, Left+14*S,Top+(10+I*23)*S,Type);
    if (!Bars) return;
    const float Base = Top+(Height-43)*S;
    const FString Station=Wayfinder::MeasurementText(Session->Preferences->Measurements().DistanceText(15.,0));
    const FString Labels[] = {Station+TEXT(" upwind"), TEXT("Gust here"), Station+TEXT(" downwind")};
    for (int32 I=0; I<3; ++I)
    {
        const float X = Left + (14+87*I)*S;
        Label(Labels[I], Ink, X,Base,Small);
        DrawRect(FLinearColor(.11f,.17f,.18f),X,Base+20*S,76*S,6*S);
        if (GustLevels[I] > 0.) DrawRect(I==1 ? Brass : Paper, X,Base+20*S,76*S*GustLevels[I],6*S);
    }
    if (HasWind)
    {
        const FVector2D Dir(FMath::Sin(WindAngle), -FMath::Cos(WindAngle)), Across(-Dir.Y,Dir.X);
        const FVector2D Mid(Left+262*S,Top+42*S), Tip = Mid + Dir*(10*S);
        auto Line = [&](FVector2D Start){ DrawLine(Start.X,Start.Y,Tip.X,Tip.Y,Brass,1.5f*S); };
        Line(Mid-Dir*(10*S));
        Line(Tip-(Dir+Across)*(5*S));
        Line(Tip-(Dir-Across)*(5*S));
    }
}

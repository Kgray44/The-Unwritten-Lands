#include "Horizon.h"
#include "CoastField.h"
#include "CoastGust.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

float AIsland::GustAt(FVector WorldPosition, double ServerSeconds, float LagSeconds) const
{
    if (WindVelocity.Size()<.001) return 0.f;
    const FVector2D Dir=WindVelocity.GetSafeNormal();
    const FVector2D P=FVector2D(WorldPosition)*.01;
    const auto Local=Coast::Air(float(P|Dir),float(P|FVector2D(-Dir.Y,Dir.X)),float(ServerSeconds-LagSeconds));
    return Local.Front*(HasFace() ? Climate.GustAt(ServerSeconds) : 1.f);
}

void AHorizonController::EndPlay(const EEndPlayReason::Type Reason)
{
    RestoreQuality();
    if (WindLoop.IsValid()) WindLoop->Stop();
    if (SurfLoop.IsValid()) SurfLoop->Stop();
    if (RainLoop.IsValid()) RainLoop->Stop();
    Super::EndPlay(Reason);
}

void AHorizonController::Listen(ACharacter* Walker, float Delta)
{
    AudioElapsed+=Delta;
    if (AudioElapsed<.05f) return;
    const float Dt=FMath::Min(AudioElapsed,.2f);
    AudioElapsed=0.f;
    if (!Soundscape.IsValid())
    {
        TActorIterator<AIsland> It(GetWorld());
        if (!It) return;
        Soundscape=*It;
    }
    AIsland* Island=Soundscape.Get();
    if (!Island->Ready || !Island->Boughs || !Island->Swash || !GetWorld()->AllowAudioPlayback()) return;
    const bool AtView=ReferenceIndex!=INDEX_NONE && PlayerCameraManager;
    const FVector P=AtView ? PlayerCameraManager->GetCameraLocation() : Walker->GetActorLocation();
    const FVector2D XY=FVector2D(P-Island->GetActorLocation())*.01;
    const auto* State=GetWorld()->GetGameState();
    const double Clock=State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const FVector2D Upwind=XY-Island->WindVelocity.GetSafeNormal()*20.;
    const float Height=Island->ElevationMetres(XY);
    const float Exposure=1.f-.78f*float(Coast::Ramp(1.,9.,Island->ElevationMetres(Upwind)-Height));
    const float Gust=Island->GustAt(P,Clock,.25f);
    const float Speed=FMath::Clamp(float(Island->WindAt(Clock).Size()/10.),0.f,1.f);
    const float Beach=1.f-float(Coast::Ramp(.5,9.,Height));
    WindLevel=FMath::Lerp(WindLevel,Exposure*Speed*(.48f+.52f*Gust),1.f-FMath::Exp(-Dt/.35f));
    const float SurfGain=FMath::Clamp(.72f+.28f*Island->SwellAt(Clock),.7f,1.2f);
    const float ProfileGain=Island->HasFace() ? Island->ClimateAt(Clock).Surf : 1.f;
    const float TargetSurf=FMath::Min(1.f,(.05f+.84f*Beach)*(.8f+.2f*Speed)*SurfGain*ProfileGain);
    SurfLevel=FMath::Lerp(SurfLevel,TargetSurf,1.f-FMath::Exp(-Dt/.75f));
    auto Mix = [this,Island](TWeakObjectPtr<UAudioComponent>& Loop, USoundBase* Sound, float Volume)
    {
        const float Gain=Island->Ambience*Volume;
        if (!Loop.IsValid())
        {
            if (Gain<.001f) return;
            Loop=UGameplayStatics::SpawnSound2D(this,Sound,Gain);
        }
        else Loop->SetVolumeMultiplier(Gain);
    };
    Mix(WindLoop,Island->Boughs,WindLevel);
    Mix(SurfLoop,Island->Swash,SurfLevel);
    if (Island->Showers)
    {
        // Follow the local shower cell, including at a fixed coast camera.
        // Keep sheltered gusts quieter and let the last drops decay.
        const float Rain=Island->RainAt(P,Clock);
        const float Target=Rain*(.58f+.14f*Exposure+.12f*Gust+.08f*Beach);
        RainLevel=FMath::Lerp(RainLevel,Target,1.f-FMath::Exp(-Dt/(Target>RainLevel?.28f:.62f)));
        if (RainLevel>.002f) Mix(RainLoop,Island->Showers,RainLevel);
        else if (RainLoop.IsValid())
        {
            RainLoop->Stop();
            RainLoop.Reset();
        }
        if (Clock>=NextRainReport && FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
        {
            NextRainReport=Clock+.5;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_RAIN_AUDIO rain=%.3f gain=%.3f playing=%d view=%d"),
                Rain,Island->Ambience*RainLevel,RainLoop.IsValid() && RainLoop->IsPlaying(),AtView);
        }
    }
    const float Move=float(Walker->GetVelocity().Size2D());
    if (AtView || !Walker->GetCharacterMovement()->IsMovingOnGround() || Move<40.f)
    {
        Stride=0.f;
        return;
    }
    Stride+=Move*Dt;
    const float Step=FMath::Clamp(94.f+.115f*Move,100.f,190.f);
    if (Stride<Step || Island->Treads.IsEmpty()) return;
    Stride=FMath::Fmod(Stride,Step);
    const int32 Index=Footfall++%Island->Treads.Num();
    const bool Wet=Island->Splash && Height<2.f && Island->WaterAt(P,Clock).Valid;
    if (USoundBase* Sound=Wet ? Island->Splash.Get() : Island->Treads[Index].Get())
        UGameplayStatics::PlaySound2D(this,Sound,Island->Ambience*(.45f+Move*.00042f),
            (1.02f-.16f*Beach)*(Index%2?.975f:1.025f),0.f,nullptr,this,false);
    if (FParse::Param(FCommandLine::Get(),TEXT("CoastAudio")))
        UE_LOG(LogTemp,Display,TEXT("GENESIS_AUDIO foot=%d gust=%.3f wind=%.3f surf=%.3f loops=%d"),
               Footfall,Gust,WindLevel,SurfLevel,WindLoop.IsValid() && SurfLoop.IsValid()
               && WindLoop->IsPlaying() && SurfLoop->IsPlaying());
}

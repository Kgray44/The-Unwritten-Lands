#pragma once
#include "SurveyFoam.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace WayfinderII::SurveyHost
{
// A single visit-local rapid. Reuse the island's mono whitewater loop.
// These are listening distances and mix controls, not river discharge.
struct FSurveyRoar
{
    TWeakObjectPtr<UAudioComponent> Voice;
    float Gain=0.f,Cover=0.f,Clock=0.f,Report=0.f;
    bool Screened=false;
    void Stop()
    {
        if (auto* Loop=Voice.Get())
        {
            Loop->Stop();
            Loop->DestroyComponent();
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_ROAR stop=1"));
        }
        Voice.Reset();
        Gain=Cover=Clock=Report=0.f;
        Screened=false;
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    void Update(APlayerController& PC,AIsland& Island,AActor& Host,const FSurveyFoam& Foam,
                const FVector& Origin,bool AtFalls,bool Walking,bool AtTree,float Dt)
    {
        static const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("ProvinceRoar"));
        if (Trial) Mix(PC,Island,Host,Foam,Origin,AtFalls,Walking,AtTree,Dt);
    }
#endif

    // For an ordinary valley the resolved local listener owns the distance
    // gate. The impact, receiving depth and registered sheet are still required.
    void Mix(APlayerController& PC,AIsland& Island,AActor& Host,const FSurveyFoam& Foam,
             const FVector& Origin,bool InRange,bool Walking,bool AtTree,float Dt)
    {
        auto* World=Host.GetWorld();
        const auto& Jet=Foam.Jet;
        auto* Film=Foam.Film.Get();
        if (!World || !World->AllowAudioPlayback() || !PC.IsLocalController() ||
            PC.GetWorld()!=World || PC.GetNetMode()!=NM_Standalone || !PC.PlayerCameraManager ||
            !Island.Riffle || Island.Ambience<=0.f || !InRange || !Jet.Active ||
            !Film || !Film->IsRegistered() || !Film->IsVisible() || !Film->GetProcMeshSection(1) ||
            Foam.SheetPoints.Num()!=(Jet.Streams+1)*(Jet.Steps+1))
        {
            Stop();
            return;
        }
        const FVector Ear=PC.PlayerCameraManager->GetCameraLocation();
        const FVector Strike=Foam.Impact(Jet.Streams/2);
        double Depth=0.;
        const double Gap=FMath::Abs(Jet.Receiving(Strike,&Depth)-Strike.Z);
        const FVector Source=Origin+Strike+FVector(0.,0.,55.);
        const float Metres=float(FVector::Distance(Source,Ear)*.01);
        if (!(Metres<95.f && Depth>3. && Gap<.1)) { Stop(); return; }

        // Query the actual survey collision, including the cliff walls.
        // The home island's terrain field ends kilometres from here.
        Clock-=Dt;
        if (Clock<=0.f)
        {
            FCollisionQueryParams Filter;
            if (APawn* Pawn=PC.GetPawn()) Filter.AddIgnoredActor(Pawn);
            Screened=World->LineTraceTestByChannel(Ear,Source,ECC_Camera,Filter);
            Clock=.125f;
        }
        auto* Loop=Voice.Get();
        if (!Loop) Cover=Screened ? 1.f : 0.f;
        Cover=FMath::Lerp(Cover,Screened ? 1.f : 0.f,1.f-FMath::Exp(-Dt/.24f));
        const float Span=float((Jet.Left+Jet.Right)*.01);
        const float Height=float((Jet.Lip.Z-Jet.PoolZ)*.01);
        const float Scale=FMath::Clamp(.50f+.036f*Height+.029f*Span,.45f,1.f);
        const float Target=Island.Ambience*Scale*(1.f-.53f*Cover)*
            (1.f-FMath::SmoothStep(65.f,95.f,Metres))/FMath::Sqrt(1.f+FMath::Square(Metres/14.f));
        Gain=FMath::Lerp(Gain,Target,1.f-FMath::Exp(-Dt/.16f));
        if (!Loop && Gain<.002f) return;
        if (!Loop)
        {
            Loop=NewObject<UAudioComponent>(&Host,NAME_None,RF_Transient);
            Loop->bAutoActivate=false;
            Loop->bAllowSpatialization=true;
            Loop->bStopWhenOwnerDestroyed=true;
            Loop->SetAbsolute(true,true,true);
            FSoundAttenuationSettings Pan;
            Pan.bAttenuate=false;
            Pan.bSpatialize=true;
            Pan.NonSpatializedRadiusStart=FMath::Clamp(Span*64.f,180.f,720.f);
            Pan.NonSpatializedRadiusEnd=90.f;
            Loop->SetAttenuationOverrides(Pan);
            Loop->SetOverrideAttenuation(true);
            Loop->SetSound(Island.Riffle.Get());
            Loop->SetWorldLocation(Source);
            Loop->RegisterComponent();
            if (!Loop->IsRegistered()) { Loop->DestroyComponent(); return; }
            Voice=Loop;
        }
        Loop->SetWorldLocation(FMath::Lerp(Loop->GetComponentLocation(),Source,1.-FMath::Exp(-Dt/.19)));
        Loop->SetVolumeMultiplier(Gain);
        Loop->SetPitchMultiplier(FMath::Clamp(1.f-.018f*Height,.78f,.97f));
        Loop->SetLowPassFilterEnabled(true);
        const float Cutoff=FMath::Lerp(12500.f,1500.f,Cover)/(1.f+Metres*.011f);
        Loop->SetLowPassFilterFrequency(Cutoff);
        if (!Loop->IsPlaying()) Loop->Play();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Report-=Dt;
        if (Report<=0.f)
        {
            UE_LOG(LogTemp,Display,TEXT("PROVINCE_ROAR seed=%u voice=%u walk=%d tree=%d paused=%d playing=%d distance_m=%.2f depth_cm=%.3f gain=%.4f cover=%.3f cutoff=%.1f"),
                Foam.SourceSeed,Loop->GetUniqueID(),int(Walking),int(AtTree),int(PC.IsPaused()),int(Loop->IsPlaying()),
                Metres,Depth,Gain,Cover,Cutoff);
            Report=.25f;
        }
#else
        (void)Walking;
        (void)AtTree;
#endif
    }
};
}

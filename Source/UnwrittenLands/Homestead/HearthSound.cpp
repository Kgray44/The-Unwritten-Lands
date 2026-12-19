#include "HearthSound.h"
#include "Homestead.h"
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundWaveProcedural.h"

void AHomeAssembly::Sound(const AIsland& Island,float Rain)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    const bool Near=PC && PC->IsLocalController() && PC->PlayerCameraManager &&
        FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(),GetActorLocation())<1400.*1400.;
    if (!Near || Island.Ambience<=0.f || !GetWorld()->AllowAudioPlayback())
    {
        if (Crackle) Crackle->DestroyComponent();
        Crackle=nullptr;
        return;
    }
    if (!Crackle)
    {
        Synth.Noise=Piece.Id.A|1u;
        auto* Clip=NewObject<USoundWaveProcedural>(this);
        Clip->SetSampleRate(FHearthSound::Rate);
        Clip->NumChannels=1;
        Clip->Duration=INDEFINITELY_LOOPING_DURATION;
        Crackle=NewObject<UAudioComponent>(this);
        Crackle->SetupAttachment(GetRootComponent());
        Crackle->bAutoActivate=false;
        Crackle->bAllowSpatialization=true;
        Crackle->bStopWhenOwnerDestroyed=true;
        FSoundAttenuationSettings Pan;
        Pan.bAttenuate=true;
        Pan.bSpatialize=true;
        Pan.AttenuationShapeExtents=FVector(115.,0.,0.);
        Pan.FalloffDistance=1050.f;
        Crackle->SetAttenuationOverrides(Pan);
        Crackle->SetOverrideAttenuation(true);
        Crackle->SetSound(Clip);
        Crackle->RegisterComponent();
    }
    auto* Clip=CastChecked<USoundWaveProcedural>(Crackle->GetSound());
    // Refill at most half a second per tick. Stop queue growth if audio is paused.
    if (Clip->GetAvailableAudioByteCount()<FHearthSound::Rate)
    {
        int16 Block[FHearthSound::Rate/2];
        for (int16& V : Block) V=Synth.Sample();
        Clip->QueueAudio(reinterpret_cast<const uint8*>(Block),sizeof(Block));
    }
    Crackle->SetVolumeMultiplier(.55f*Island.Ambience*(1.f-.65f*Rain));
    if (!Crackle->IsPlaying()) Crackle->Play();
}

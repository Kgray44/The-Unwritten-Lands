#pragma once

#include "Action.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace Tether
{
// Short local mechanical cues. One bounded voice, released on stow.
// Transient PCM avoids a new asset writer or a dependency on a test map.
struct FRatchet
{
    TWeakObjectPtr<UAudioComponent> Voice;
    TWeakObjectPtr<USoundWaveProcedural> Train;
    uint64 Heard = 0;
    double Remaining = 0.;

    void Build(USceneComponent* Root)
    {
        auto* Speaker = NewObject<UAudioComponent>(Root->GetOwner(),NAME_None,RF_Transient);
        Speaker->bAutoActivate = false;
        Speaker->bAutoDestroy = false;
        Speaker->bAllowSpatialization = false;
        Speaker->SetupAttachment(Root);
        Speaker->RegisterComponent();
        Speaker->SetVolumeMultiplier(.32f);
        Voice = Speaker;
    }
    void Clear()
    {
        if (auto* Speaker = Voice.Get())
        {
            Speaker->Stop();
            Speaker->DestroyComponent();
        }
        Voice.Reset();
        Train.Reset();
    }
    // Coalesce fast ratchet teeth into short groups on the same voice.
    // Never queue a backlog behind the catch or an emergency release.
    void Pulse(double Pitch, double Load, bool Stop)
    {
        auto* Speaker=Voice.Get();
        if (!Speaker || (!Train.IsValid() && Remaining>0.)) return;
        auto* Wave=Train.Get();
        constexpr int Rate=24000;
        if (Wave && ((Remaining>.105 && !Stop) || Wave->GetAvailableAudioByteCount()>0)) return;
        if (!Wave)
        {
            Wave=NewObject<USoundWaveProcedural>(Speaker,NAME_None,RF_Transient);
            Wave->SetSampleRate(Rate);
            Wave->NumChannels=1;
            Wave->bLooping=false;
            Speaker->SetSound(Wave);
            Train=Wave;
        }
        constexpr int Count=Rate/28;
        int16 Pcm[Count];
        const double Hz=Stop ? 216. : 860.*Pitch;
        const double Gain=Stop ? .71 : .23+.37*Load;
        for (int I=0; I<Count; ++I)
        {
            const double T=double(I)/Rate;
            const double Phase=2.*UE_DOUBLE_PI*Hz*T;
            const double Tick=.65*FMath::Sin(Phase)+.35*FMath::Sin(2.63*Phase);
            Pcm[I]=int16(28000.*Gain*Tick*FMath::Exp(-(Stop ? 148. : 235.)*T));
        }
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm),sizeof(Pcm));
        if (!Speaker->IsPlaying()) Speaker->Play();
        Remaining=.17;
    }
    void Update(ECue Cue, uint64 Serial, double Dt)
    {
        auto* Speaker = Voice.Get();
        if (!Speaker) return;
        if (Remaining>0.)
        {
            Remaining -= Dt;
            if (Remaining<=0.) { Speaker->Stop(); Train.Reset(); }
        }
        if (Heard==Serial) return;
        Heard = Serial;

        constexpr int Rate = 24000;
        constexpr int Count = Rate/6;
        int16 Pcm[Count];
        uint32 Noise = 353;
        double Tone = 460., Echo = 0., Ring = 55., Rush = .06;
        switch (Cue)
        {
        case ECue::Fired: Tone=184.; Rush=.54; Ring=32.; break;
        case ECue::Caught: Tone=769.; Echo=.039; Ring=29.; break;
        case ECue::Glanced: Tone=1328.; Rush=.25; break;
        case ECue::Lost:
        case ECue::Missed: Tone=256.; Rush=.19; break;
        case ECue::Blocked: Tone=138.; Ring=91.; break;
        case ECue::Released: Tone=548.; Echo=.016; break;
        case ECue::Returned: Tone=355.; Echo=.025; break;
        default: return;
        }
        auto Strike=[&](double T)
        {
            const double Angle = T*Tone*2.*UE_DOUBLE_PI;
            return FMath::Exp(-Ring*T)*(.44*FMath::Sin(Angle)+.18*FMath::Sin(2.72*Angle));
        };
        for (int I=0; I<Count; ++I)
        {
            const double T = double(I)/Rate;
            Noise = Noise*1664525u+1013904223u;
            const double Click = (double(Noise>>16)/32768.-1.)*Rush*FMath::Exp(-35.*T);
            const double Second = Echo && T>Echo ? .8*Strike(T-Echo) : 0.;
            Pcm[I] = int16(FMath::Clamp(Strike(T)+Second+Click,-1.,1.)*28000.);
        }
        Speaker->Stop();
        Train.Reset();
        auto* Wave = NewObject<USoundWaveProcedural>(Speaker,NAME_None,RF_Transient);
        Wave->SetSampleRate(Rate);
        Wave->NumChannels = 1;
        Wave->Duration = float(Count)/Rate;
        Wave->bLooping = false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm),sizeof(Pcm));
        Speaker->SetSound(Wave);
        Speaker->Play();
        Remaining = .21;
    }
};
}

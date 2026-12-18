#pragma once

#include "Machine.h"
#include <array>
#include <cstdint>

#if !defined(INGENUITY_MILL_PCM_TEST)
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"
#endif

namespace Ingenuity
{
// Only the last committed physical readings drive the sound. In particular,
// a stalled wheel can spill water and a battery can run a tool with the wheel stopped.
struct FMillMix
{
    float Flow=0, Shaft=0, Generator=0, Pump=0, Blade=0;

    static FMillMix Read(const Machine& M)
    {
        if (M.Quiet()) return {};
        auto Unit=[](double X) { return X>0. ? float(std::min(X,1.)) : 0.f; };
        const Reading& R=M.Meter;
        const double Forward=R.Water.Valid ? R.Water.FlowM3s : 0.;
        const double Back=R.Return.Valid ? -R.Return.FlowM3s : 0.;
        const float Motor=R.Electric.Valid ? Unit(R.Electric.MotorJ/(80.*Machine::Step)) : 0.f;
        return {
            Unit(Forward/.025+Back/.015),
            Unit(M.Speed/Machine::MaxSpeed),
            M.AC() ? Unit(R.Alternating.RealW/150.) : Unit(R.Electric.GeneratedJ/(150.*Machine::Step)),
            M.Motion.Enabled ? Unit(M.Motion.Pump.Speed/245.) : (M.Mode==ReturnPump || M.Mode==Centrifugal ? Motor : 0.f),
            (M.Motion.Enabled ? Unit(M.Motion.Saw.Speed/M.Tool.MaxRadS) : (M.Mode==Saw ? Motor : 0.f))*
                (.08f+.92f*float(std::abs(std::sin(M.Tool.Angle))))
        };
    }

    bool Audible() const { return Flow+Shaft+Generator+Pump+Blade>0.f; }
};

// One original mono voice. All phase, filter and noise state belongs to the
// fixture. No global random stream, simulation feedback or audio-thread callback.
struct FMillSynth
{
    static constexpr int Rate=32000, Frames=1024, MaxBlocks=3;
    using Block=std::array<std::int16_t,Frames>;
    static constexpr int Bytes=Frames*sizeof(std::int16_t);
    static int BlocksDue(int QueuedBytes)
    {
        if (QueuedBytes<0 || QueuedBytes>=Bytes*MaxBlocks) return 0;
        return (Bytes*MaxBlocks-QueuedBytes)/Bytes;
    }

    void Fill(const FMillMix& Target,Block& Out)
    {
        constexpr float Tau=6.283185307f;
        auto Tone=[](float& Phase,float Hz)
        {
            Phase+=Tau*Hz/Rate;
            if (Phase>=Tau) Phase-=Tau;
            return std::sin(Phase);
        };
        for (auto& Sample : Out)
        {
            // Smooth control changes over about 10 ms, including initial attack.
            auto Ease=[](float& Value,float To) { Value+=(To-Value)*.0031f; };
            Ease(Level.Flow,Target.Flow);
            Ease(Level.Shaft,Target.Shaft);
            Ease(Level.Generator,Target.Generator);
            Ease(Level.Pump,Target.Pump);
            Ease(Level.Blade,Target.Blade);

            Seed^=Seed<<13;
            Seed^=Seed>>17;
            Seed^=Seed<<5;
            const float Noise=float(Seed>>8)*(1.f/8388608.f)-1.f;
            Spray+=(Noise-Spray)*(.12f+.34f*Level.Flow);
            Wash+=(Spray-Wash)*.025f;
            const float Stream=Level.Flow*(.32f*Spray+.24f*Wash);

            // Eight pinion teeth. Each contact excites a brief wooden knock
            // over a lower bearing note that follows the turning shaft.
            Tooth+=Level.Shaft*float(Machine::MaxSpeed)*8.f/(Rate*Tau);
            if (Tooth>=1.f) { Tooth-=1.f; Strike=1.f; }
            Strike*=.9978f;
            const float Shaft=Level.Shaft*(.055f*Tone(Bearing,47.f+57.f*Level.Shaft)+
                Strike*(.16f*Tone(Wood,187.f)+.07f*Noise));
            const float Dynamo=.052f*Level.Generator*Tone(Armature,98.f+216.f*Level.Shaft);
            const float Motor=.095f*Level.Pump*Tone(Impeller,65.f+59.f*Level.Pump);
            const float Rasp=.19f*Level.Blade*(Noise-Spray);
            const float Mix=Stream+Shaft+Dynamo+Motor+Rasp;
            Sample=std::int16_t(std::clamp(Mix,-1.f,1.f)*32767.f);
        }
    }

private:
    std::uint32_t Seed=0x8c1f2e35u;
    FMillMix Level;
    float Spray=0, Wash=0, Tooth=0, Strike=0;
    float Bearing=0, Wood=0, Armature=0, Impeller=0;
};

#if !defined(INGENUITY_MILL_PCM_TEST)
struct FMillSound
{
    void Stop()
    {
        if (Stream.IsValid())
            if (auto* C=Voice.Get()) C->FadeOut(.025f,0.f);
        Stream.Reset();
    }

    void Present(AActor& Owner,const Machine& M)
    {
        static const bool Muted=FParse::Param(FCommandLine::Get(),TEXT("NoSound")) ||
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
        UWorld* World=Owner.GetWorld();
        const FVector Hub(0,-65,105);
        if (Muted || M.Quiet() || Owner.IsHidden() || !World || !World->AllowAudioPlayback() ||
            Owner.GetNetMode()==NM_DedicatedServer ||
            !UGameplayStatics::AreAnyListenersWithinRange(&Owner,Owner.GetActorTransform().TransformPosition(Hub),
                                                         Stream.IsValid() ? 1950.f : 1750.f))
        {
            Stop();
            return;
        }
        // Commands clear the last reading until the next fixed step.
        if (!M.Meter.Water.Valid) return;
        const FMillMix Mix=FMillMix::Read(M);
        if (!Mix.Audible()) { Stop(); return; }
        UAudioComponent* C=Voice.Get();
        if (!C)
        {
            C=NewObject<UAudioComponent>(&Owner);
            C->bAutoActivate=false;
            C->bAutoDestroy=false;
            C->bAllowSpatialization=true;
            C->bStopWhenOwnerDestroyed=true;
            FSoundAttenuationSettings Pan;
            Pan.bAttenuate=true;
            Pan.bSpatialize=true;
            Pan.AttenuationShapeExtents=FVector(200.);
            Pan.FalloffDistance=1800.f;
            Pan.NonSpatializedRadiusStart=90.f;
            Pan.NonSpatializedRadiusEnd=35.f;
            C->SetAttenuationOverrides(Pan);
            C->SetOverrideAttenuation(true);
            C->SetupAttachment(Owner.GetRootComponent());
            C->SetRelativeLocation(Hub);
            C->RegisterComponent();
            Voice=C;
            Stream.Reset();
        }
        auto* Wave=Stream.Get();
        if (!Wave)
        {
            // A previous fade might still be playing. ResetAudio clears its
            // byte counter asynchronously, so give a fresh start a fresh FIFO.
            C->Stop();
            Wave=NewObject<USoundWaveProcedural>(C);
            Wave->SetSampleRate(FMillSynth::Rate);
            Wave->NumChannels=1;
            Wave->bLooping=true;
            Wave->Duration=INDEFINITELY_LOOPING_DURATION;
            C->SetSound(Wave);
            Stream=Wave;
            Synth={};
            RetryAt=0.;
        }
        // At most 96 ms (6144 bytes) at the producer, even during pause or
        // virtualisation. Never catch up old simulation steps as audio.
        const int Count=FMillSynth::BlocksDue(Wave->GetAvailableAudioByteCount());
        for (int N=0;N<Count;++N)
        {
            FMillSynth::Block PCM;
            Synth.Fill(Mix,PCM);
            Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.data()),FMillSynth::Bytes);
        }
        if (!C->IsPlaying() && World->GetTimeSeconds()>=RetryAt)
        {
            C->Play();
            RetryAt=World->GetTimeSeconds()+.5;
        }
    }

private:
    // The actor owns one registered component, which retains its current wave.
    // Neither observer handle extends their lifetime past teardown.
    TWeakObjectPtr<UAudioComponent> Voice;
    TWeakObjectPtr<USoundWaveProcedural> Stream;
    FMillSynth Synth;
    double RetryAt=0.;
};
#endif
}

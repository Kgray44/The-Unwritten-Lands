#pragma once

#include "../WayfinderMenu.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundWave.h"

namespace WayfinderII
{
// Two original, non-looping one-shots per local UI session. Load only once,
// never block an input for audio and never replay an event that was missed.
class FTide
{
    TSoftObjectPtr<USoundWave> Step{FSoftObjectPath(TEXT("/Game/UnwrittenLands/WayfinderII/Audio/TideStep.TideStep"))};
    TSoftObjectPtr<USoundWave> Press{FSoftObjectPath(TEXT("/Game/UnwrittenLands/WayfinderII/Audio/TideSelect.TideSelect"))};
    TSharedPtr<FStreamableHandle> Stream;
    double Next=0.;
public:
    FTide()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("SilentWayfinder"))) return;
        TArray<FSoftObjectPath> Files;
        for (const auto& Sound:{Step,Press})
            if (FPackageName::DoesPackageExist(Sound.ToSoftObjectPath().GetLongPackageName()))
                Files.Add(Sound.ToSoftObjectPath());
        if (Files.Num()) Stream=UAssetManager::GetStreamableManager().RequestAsyncLoad(Files);
    }
    void Play(const FWayfinderSession& Player,bool Select)
    {
        if (!Stream || !Player.PC.IsValid() || !Player.PC->IsLocalController() ||
            !Player.Preferences.IsValid() || Player.Preferences->Options.Master==0) return;
        const double Now=FPlatformTime::Seconds();
        if (!Select && Now<Next) return;
        auto* Wave=(Select ? Press : Step).Get();
        if (!Wave || Wave->bLooping) return;
        Next=Now+(Select ? .14 : .075);
        UGameplayStatics::PlaySound2D(Player.PC.Get(),Wave,Select ? .32f : .24f,1.f,0.f,nullptr,Player.PC.Get(),true);
    }
};
inline void PrepareCues(FWayfinderSession& Player)
{
    if (!Player.Tide) Player.Tide=MakeShared<FTide>();
}
inline void Cue(FWayfinderSession& Player,bool Select)
{
    if (Player.Tide) Player.Tide->Play(Player,Select);
}
}

#pragma once
#include "CoreMinimal.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "MeadowTrace.h"
#include "WindwardIdentity.h"
#include "MeadowBounds.h"
#include "EngineUtils.h"

namespace Unwritten::Perception
{
// One disposable, GT-owned observer per O00 PIE view. No UObject capture
// on workers, visibility readback, camera mutation or component updates.
class FMeadowObserver final
{
    FMeadowTrace Trace;
    FWindwardIdentity ReferenceIsland;
    TWeakObjectPtr<AIsland> Island;
    const uint64 FirstFrame;

public:
    explicit FMeadowObserver(uint64 Start) : FirstFrame(Start) {}

    void Observe(UWorld* InWorld, const FSceneViewFamily& Family)
    {
        check(IsInGameThread());
        if (!Family.bIsMainViewFamily || !Trace.Available()) return;
        const double Start=FPlatformTime::Seconds();
        if (!InWorld || Family.FrameCounter!=GFrameCounter || !Family.EngineShowFlags.Rendering ||
            Family.EngineShowFlags.HitProxies || Family.Views.Num()!=1 || !Family.Views[0])
            return Trace.Reject();
        const FSceneView& V=*Family.Views[0];
        if (!V.bIsGameView || V.Family!=&Family || V.StereoPass!=EStereoscopicPass::eSSP_FULL ||
            V.bIsSceneCapture || V.bIsReflectionCapture || V.bIsPlanarReflection ||
            V.bIsVirtualTexture || V.CustomRenderPass)
            return Trace.Reject();
        if (Island.IsExplicitlyNull())
        {
            for (TActorIterator<AIsland> It(InWorld);It;++It)
            {
                if (Island.IsValid()) return Trace.Reject();
                Island=*It;
            }
        }
        const AIsland* Land=Island.Get();
        if (!IsValid(Land) || Land->GetWorld()!=InWorld) return Trace.Reject();
        if (!Land->Ready || !ReferenceIsland.Observe(Land->Recipe.Version,Land->Recipe.Seed,
            Land->Recipe.Radius,Land->Recipe.Relief,Land->Digest)) return Trace.Reject();
        FMeadowRow Row{};
        Row.Frame=Family.FrameCounter;
        Row.ViewKey=V.GetViewKey();
        if (!CountMeadowBounds(Land,V,Row)) return Trace.Reject();
        Row.Microseconds=(FPlatformTime::Seconds()-Start)*1.e6;
        Trace.Append(Row);
    }

    bool Emit(const TCHAR* Label, const Observatory::FViewJournal& Reference, uint32 Raw) const
    {
        check(IsInGameThread());
        const auto Out=Trace.Finish(Reference,FirstFrame,Raw);
        if (!Out) return false;
        if (ReferenceIsland.Current())
            UE_LOG(LogTemp,Display,TEXT("GENESIS_OBSERVER_WORLD role=%s recipe=7 digest=84a44bd3"),Label);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_PERCEPTION role=%s n=%u empty=%u components=%llu instances=%llu potential=%llu outside=%llu unknown=%llu total_us=%.6f max_us=%.6f"),
               Label,Out->Samples,Out->Empty,uint64(Out->Components),uint64(Out->Instances),
               uint64(Out->Potential),uint64(Out->Outside),uint64(Out->Unknown),Out->TotalUs,Out->MaxUs);
        return true;
    }
};
}
#endif

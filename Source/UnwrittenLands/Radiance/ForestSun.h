#pragma once

#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Radiance::ForestSun
{
// Keep the partial development comparisons independent of the ordinary look.
inline bool Extra(const TCHAR* Option)
{
    const TCHAR* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("NoRadianceForest"))) return false;
#if UE_BUILD_DEVELOPMENT
    if (FParse::Param(Args,TEXT("RadianceShafts")) || FParse::Param(Args,TEXT("RadianceCloudShadow")))
        return FParse::Param(Args,Option);
#endif
    return true;
}

struct FPlan
{
    bool Shafts=false, Shadows=false;
    float Strength=0.f;
};

// Leave explicit A-D measurements unchanged. The E composite still uses D's
// volume. F adds this response. Promotion is independent of development flags.
inline FPlan Resolve(bool Wildwood,bool Linked,bool Promote)
{
    static const bool Off=FParse::Param(FCommandLine::Get(),TEXT("NoRadianceForest"));
    if (Off) return {};
#if UE_BUILD_DEVELOPMENT
    static const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("RadianceForest"));
    static const bool Shafts=FParse::Param(FCommandLine::Get(),TEXT("RadianceShafts"));
    static const bool Shadows=FParse::Param(FCommandLine::Get(),TEXT("RadianceCloudShadow"));
    if (!Trial && (Shafts || Shadows)) return {Shafts,Shadows && Linked,0.f};
    Promote|=Trial;
#endif
    if (!Promote || !Wildwood) return {};

    // Re-read values for live scalability changes without modifying the
    // user's grid, shadow distance, cloud map or history settings.
    static const auto* Quality=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ShadowQuality"));
    static const auto* Fog=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Fog"));
    static const auto* Volume=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"));
    static const auto* Grid=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog.GridPixelSize"));
    static const auto* Depth=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog.GridSizeZ"));
    static const auto* Cloud=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricCloud"));
    static const auto* Shadow=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricCloud.ShadowMap"));
    if (!Quality || Quality->GetInt()<3) return {};
    const int32 Pixels=Grid ? Grid->GetInt() : 0, Slices=Depth ? Depth->GetInt() : 0;
    const bool Rays=Fog && Fog->GetInt()>0 && Volume && Volume->GetInt()>0 &&
        Pixels>0 && Pixels<=16 && Slices>=64;
    const bool Map=Linked && Cloud && Cloud->GetInt()>0 && Shadow && Shadow->GetInt()>0;
    // F is the full-strength comparison. Keep canopy contrast for ordinary walks.
    float Amount=.55f;
#if UE_BUILD_DEVELOPMENT
    if (Trial && Pixels<=8 && Slices>=128) Amount=1.f;
#endif
    return {Rays,Map,Rays ? Amount : 0.f};
}

// Budget the first layer at its origin, independently of camera height.
// At and above it .034 * 3000 * .5/1000 yields optical depth <= .051
// over 30 m. Never thin denser weather or change authored two-layer fog.
inline float Extinction(float Base,float Density,float Second,float Amount)
{
    if (!(Amount>0.f && Density>0.f && Base>0.f && Second==0.f)) return Base;
    const float Limit=FMath::Min(3.8f*Base,.034f/Density);
    return Limit>Base ? FMath::Lerp(Base,Limit,Amount) : Base;
}
}

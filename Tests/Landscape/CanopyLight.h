#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CanopyWalk.h"
#include "../../Source/UnwrittenLands/Horizon.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "CoreGlobals.h"

namespace Living::CanopyWalk
{
// Bind once on the game thread. Additional or missing active daytime
// keys invalidate the comparison. Never create a light or change a view.
inline UDirectionalLightComponent* Day(UWorld* World)
{
    UDirectionalLightComponent* Found=nullptr;
    const auto Accept=[&](UDirectionalLightComponent* Key)
    {
        if (!IsValid(Key) || !Key->IsRegistered() || !Key->IsVisible() || Key->bHiddenInGame ||
            !Key->GetOwner() || Key->GetOwner()->IsHidden() || !Key->IsUsedAsAtmosphereSunLight() ||
            Key->GetAtmosphereSunLightIndex()!=0 || !(Key->Intensity>0.f)) return true;
        if (Found) return false;
        Found=Key;
        return true;
    };
    for (TActorIterator<ADirectionalLight> It(World);It;++It)
        if (!Accept(It->FindComponentByClass<UDirectionalLightComponent>())) return nullptr;
    for (TActorIterator<AIsland> It(World);It;++It)
    {
        TInlineComponentArray<UDirectionalLightComponent*> Keys;
        It->GetComponents(Keys);
        for (auto* Key:Keys) if (!Accept(Key)) return nullptr;
    }
    return Found;
}

inline bool LogLight(AIsland& Island,const T::Route& R,unsigned Stop,unsigned Bearing,bool Back,
    const FVector& Feet,const FVector& Eye,const FRotator& Actual,const UDirectionalLightComponent* Sun)
{
    if (Stop>=T::Stops || (Bearing!=1 && Bearing!=5 && Bearing!=6) ||
        !Sun || Day(Island.GetWorld())!=Sun || !(Sun->LightSourceAngle>0.f)) return false;
    const auto* W=Island.ReadyValley();
    const auto* Trees=Island.ReadyCanopy();
    if (!W || !Trees || W->Digest!=R.Digest || Trees->Snapshot()!=R.Parents ||
        !T::Signed(*W,*Trees)) return false;
    const auto Patch=Trees->At(*W,Feet.X,Feet.Y);
    const auto Air=Island.SampleEnvironment(Eye);
    const auto Aim=(-Sun->GetForwardVector()).Rotation();
    if (!Patch || !Air.bValid || !(Aim.Pitch>0.) || !FMath::IsFinite(Air.ServerSeconds)) return false;
    UE_LOG(LogTemp,Display,TEXT("LL_CANOPY_LIGHT gt=%llu stamp=%016llx reverse=%d stop=%u vertex=%u view=%u sole=%.5f,%.5f,%.5f eye=%.5f,%.5f,%.5f aim=%.5f,%.5f sun=%.5f,%.5f,%.6f,%.6f now=%.7f weather=%.5f,%.5f,%.5f,%.5f,%.5f,%.5f floor=%.6f,%.6f,%.6f,%.6f"),
        GFrameCounter,uint64(R.Parents),int(Back),Stop,R.Stations[Stop],Bearing,Feet.X,Feet.Y,Feet.Z,
        Eye.X,Eye.Y,Eye.Z,Actual.Pitch,Actual.Yaw,Aim.Pitch,Aim.Yaw,Sun->LightSourceAngle,Sun->Intensity,
        Air.ServerSeconds,Air.Wind.X,Air.Wind.Y,Air.Gust,Air.Rain,Air.Wetness,Air.Climate.CloudCover,
        Patch->Needles,Patch->Leaves,Patch->Moss,Patch->Regrowth);
    return true;
}
}
#endif

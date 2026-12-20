#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TrunkShape.h"
#include "../Relics/WoodBodiesUE.h"
#include "../Relics/Survivor.h"
#include "../WoodlandDisplay.h"
#include "CoreGlobals.h"

namespace Verdant::Zephyr::TrunkAir::Detail
{
// Shared by the physical-only 3303 and the independent 3303+4802 arm.
// No new authority. A current host and an approved source are prerequisites.
inline std::optional<Borrow> FromPose(AActor& island,const Relics::Canopy& trees,
                                      const Relics::Event& event,bool pine=false)
{
    static const bool roots=Verdant::Wildwood::ReviewLayer(TEXT("ZephyrRootPad"));
    if (!Relics::Bodies::Trial3303::Selected) return {};
    auto shape=Shape(event,roots,pine);
    if (!shape) return {};
    return Borrow{*shape,&island,GFrameCounter,trees.Snapshot(),0,event.Id};
}
}
#endif

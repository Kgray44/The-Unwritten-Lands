#pragma once

#include "CoreMinimal.h"

class AIsland;
namespace Verdant::Biosphere::Regional { class PilotBatch; struct RegionalBatch; }

namespace Verdant::Arbor::Pilot
{
// One game-thread handle per retained pilot. The owner must retire it
// before revoking the occupancy ticket, releasing any authorized proxy,
// replacing the origin or travelling. Never hides the retained stand.
struct FDisplay;
TSharedPtr<FDisplay> Stage(AIsland& Island,const Biosphere::Regional::PilotBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm);

// Extra Cove rows require a separate handle and all physical grants.
// Retiring it never releases the opening stand or its proxy ownership.
TSharedPtr<FDisplay> StageExtension(AIsland& Island,const Biosphere::Regional::PilotBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm);

// Separate signed revision-two patch. The caller supplies only this patch's
// complete registered proxy map and retires this handle before revoking it.
TSharedPtr<FDisplay> StageUpland(AIsland& Island,const Biosphere::Regional::RegionalBatch& Batch,
    const TMap<uint64,FTransform>& ProxyIslandCm);

// Drive from Living Landscape's existing weather cadence, including while
// staging. True means pending or visible. False releases all additive work.
bool Refresh(TSharedPtr<FDisplay>& Display,const FLinearColor& Wind,float Epoch,float Response,float Wetness);
bool Visible(const TSharedPtr<FDisplay>& Display);
void Retire(TSharedPtr<FDisplay>& Display);
}

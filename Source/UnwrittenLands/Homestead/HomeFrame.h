#pragma once

#include "CoreMinimal.h"

class AHorizonController;
class AHomeAssembly;

namespace HomeFrame
{
    // Read-only. Recheck world, ID and serial when private pixel work completes.
    // A modal may be open. No preview, camera changes or placement commands.
    bool InReach(const AHorizonController& Viewer,FGuid& Frame,int32& Serial);

    bool HasLocalPrint(const AHorizonController& Viewer,FGuid Frame);

    // Shared centre ray. Requires a possessed pawn. Returned aim is world cm.
    const AHomeAssembly* Trace(const AHorizonController& Viewer,FVector& AimPoint);
}

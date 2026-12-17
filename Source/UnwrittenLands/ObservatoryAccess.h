#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "Performance/Observatory/EngineSession.h"

namespace Unwritten::Observatory
{
// Game thread only. The module owns a single optional process-local capture.
// Query afresh on menu actions and sampling ticks. Never cache across unload.
FEngineSession* Session(bool Create=false);
}
#endif

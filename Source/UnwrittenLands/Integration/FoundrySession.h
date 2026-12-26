#pragma once
#include "CoreMinimal.h"

#if UE_BUILD_DEVELOPMENT
class AHorizonController;
class AWayfinderHUD;

namespace FoundrySession
{
    bool Begin(AHorizonController* PC, AWayfinderHUD* HUD);
    bool Running(const TCHAR* Name);
    bool Reading();
    void Finish(const TCHAR* Name, bool Passed, const TCHAR* Detail);
}
#endif

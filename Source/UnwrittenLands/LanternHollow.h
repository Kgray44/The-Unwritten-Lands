#pragma once
#include "Engine/World.h"
#include "Misc/PackageName.h"
// Private authored reference, independently available from the procedural twin.
namespace LanternHollow
{
    inline constexpr TCHAR Level[]=TEXT("/Game/Foundry/L_LanternHollow");
    inline constexpr TCHAR Home[]=TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward");
    inline bool Available() { return FPackageName::DoesPackageExist(Level); }
    inline bool Visiting(const UWorld* World)
    { return World && World->GetNetMode()==NM_Standalone && World->GetMapName().EndsWith(TEXT("L_LanternHollow")); }
}
namespace ExplorerArrival { void Fit(APawn* Pawn); }

#pragma once

#include "CoreMinimal.h"
#include "Windfall.h"

class ACharacter;
class AIsland;
class AHorizonController;
class UExplorerExpression;
class UPrimitiveComponent;

namespace Traverse
{
// Opt-in standalone adapter. Core supplies the equivalent callbacks inside
// its predicted movement path before peers can use this maneuver.
struct FWindfallBody
{
    ACharacter& Walker;
    AHorizonController& PC;
    AIsland& Land;
    UExplorerExpression& Expression;
    bool Permitted=false;
    FVector Origin{}, Forward{};
    FGuid World;
    TWeakObjectPtr<UPrimitiveComponent> Floor, Log;
    FTransform FloorAt, LogAt;
    int32 FloorItem=INDEX_NONE, LogItem=INDEX_NONE;
    bool Driving=false;

    FWindfallBody(ACharacter& InWalker, AHorizonController& InPC, AIsland& InLand,
                  UExplorerExpression& InExpression)
        :Walker(InWalker), PC(InPC), Land(InLand), Expression(InExpression) {}

    FVector Point(Offset P) const;
    bool Footing(FVector Centre, bool CheckEdges) const;
    Approach Measure();
    bool Clear(Offset A, Offset B) const;
    bool Valid(const Route& Path) const;
    bool At(Offset P) const;
    bool Begin();
    bool Move(Offset A, Offset B);
    bool Finish(bool Back);
    void Release();
};
}

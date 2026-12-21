#pragma once

#include "CoreMinimal.h"
#include "../../Tether/Action.h"
#include "../../Equipment/GrappleIntent.h"

class AWayfinderHUD;
class UCanvas;

// A single game-thread read of the current local grant. Negative readings
// are unknown. Reason is a short, time-limited refusal supplied by the host.
struct FGrappleHint
{
    Tether::EStage Stage=Tether::EStage::Stowed;
    bool AtBeam=false, Raised=false, Neutral=false, CanWind=false, Claimed=false, Crossing=false;
    bool Field=false, InRange=false, Tree=false;
    bool WindingPending=false,Winding=false,AtHook=false,Obstructed=false;
    TOptional<FVector> PracticePoint;
    GrappleMovement::Approach Approach=GrappleMovement::Approach::Wind;
    double PaidM=-1., ReachM=-1., EnergyJ=-1.;
    FString Reason,Landing;
};

namespace WayfinderII
{
    void DrawGrappleHint(AWayfinderHUD& HUD,UCanvas& Surface);
}

#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MovementBoundary.h"
#include "KestrelFlightBridge.generated.h"

// Opt-in native bridge. Core's CharacterMovement and prediction owner
// call its pure proposal at a physics boundary, apply the accepted
// acceleration exactly once and own collision, input, saves and replication.
UCLASS(ClassGroup=(UnwrittenLands), meta=(BlueprintSpawnableComponent))
class UKestrelFlightBridge : public UActorComponent
{
    GENERATED_BODY()
public:
    UKestrelFlightBridge();
    Kestrel::MovementProposal ProposeHostStep(const Kestrel::Rig& Rig,const Kestrel::MovementState& State,
        const Kestrel::FrameInput& Frame) const;
    static FVector AccelerationCmS2(const Kestrel::MovementProposal& Proposal);
    static double SweepRadiusCm(const Kestrel::Rig& Rig,double Before,double After)
    {return 100.*Kestrel::SweepRadiusM(Rig,Before,After);}
};

#include "KestrelFlightBridge.h"
#include "GameFramework/Actor.h"
UKestrelFlightBridge::UKestrelFlightBridge()
{
    PrimaryComponentTick.bCanEverTick=false;
}
Kestrel::MovementProposal UKestrelFlightBridge::ProposeHostStep(const Kestrel::Rig& Rig,
    const Kestrel::MovementState& State,const Kestrel::FrameInput& Frame)const
{
    if(!IsInGameThread()||!IsValid(GetOwner())||!GetOwner()->HasAuthority()||!GetWorld())return {};
    return Kestrel::ProposeMovement(Rig,State,Frame);
}
FVector UKestrelFlightBridge::AccelerationCmS2(const Kestrel::MovementProposal& Proposal)
{
    const auto& A=Proposal.AccelerationCmS2;
    return Proposal.Valid&&A.Finite(1.e7)?FVector(A.x,A.y,A.z):FVector::ZeroVector;
}

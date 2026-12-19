#pragma once
#include "CoreMinimal.h"

namespace WayfinderII
{
enum class EDeviceInput : uint8 { Use, Start, Previous, Next, RotateLeft, RotateRight, Move, Wire, Cancel };
enum class EDevicePhase : uint8 { Idle, Place, Move, Wire };

// A single frame of the local host's offer. The opaque identity fields are
// returned unchanged. Send must recheck the offer against the current aim.
struct FDeviceView
{
    EDevicePhase Phase=EDevicePhase::Idle;
    uint64 Binding=0,Revision=0,Subject=0,Ticket=0;
    int32 Pin=-1;
    FVector AimCm=FVector::ZeroVector;
    TOptional<FVector> OriginCm;
    FString Verb,Part,Reason;
    bool Relevant=false,Allowed=false;
};

struct FDeviceReply
{
    bool Accepted=false;
    FString Reason;
};
}

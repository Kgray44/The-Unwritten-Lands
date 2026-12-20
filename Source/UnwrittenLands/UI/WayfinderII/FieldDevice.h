#pragma once
#include "CoreMinimal.h"

namespace WayfinderII
{
enum class EDeviceInput : uint8 { Use, Start, Previous, Next, RotateLeft, RotateRight, Move, Wire, Cancel };
enum class EDevicePhase : uint8 { Idle, Place, Move, Wire };

// Pin -4. The host supplies a one-based conductor number for a selected
// end. Zero means no selection. Absent readings must not imply zero slack.
enum class ECableMode : uint8 { Start, Run, Finish, Adjust, Terminal };
struct FCableView
{
    ECableMode Mode=ECableMode::Start;
    bool CanAdjust=false;
    int32 Count=0,Number=0;
    FString Colour;
    TOptional<double> AreaMM2,LengthCm,SlackCm;
    FString Endpoint;
};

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
    TOptional<FCableView> Cable;
};

struct FDeviceReply
{
    bool Accepted=false;
    FString Reason;
    bool Adjusting=false;
};
}

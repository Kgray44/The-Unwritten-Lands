#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Action.h"

class APawn;
class UMaterialInterface;
struct FHitResult;
namespace Ingenuity::Reel { struct Report; struct Mount; }

namespace Ingenuity::LineV1
{
class Line;
struct Stamp;
struct State;
struct Ledger;
}

namespace Tether
{
namespace TreeGrip { class FAttachment; }
// Core supplies the current equipment owner and the final local view.
// Generation must change on a new equipment grant.
struct FFrame
{
    APawn* Pawn = nullptr;
    FVector Eye{}, Forward{}, Muzzle{};
    FQuat Aim = FQuat::Identity;
    uint64 WorldHi = 0, WorldLo = 0, WorldRevision = 0, Player = 0, Generation = 0;
    bool Focused = false, FirstPerson = false;
    // Set only with the paired two-hand pose. Never feed an IK-adjusted
    // right wrist back into the target for that same pose.
    bool BodyGrip = false;
    // Current zero-load inspection from the host's accepted device record.
    // Borrowed for one call. Never use a workbench preview here.
    const Ingenuity::Reel::Report* Assembly = nullptr;
    // Also set on the first competing edge, before a modal view opens.
    EHandUse Hands = EHandUse::Grapple;
};

struct FSupport
{
    uint64 Body = 0, Component = 0, Generation = 0;
    FVector Local{}, World{};
    double RatingN = 0.;
};

// Resolve is a synchronous authority query. Repeat for an existing hit to
// verify the same support and permissions, even with the camera turned away.
using FResolve = bool(*)(APawn*, const FHitResult&, FSupport&);


class FGrapple
{
public:
    FGrapple();
    ~FGrapple();
    FGrapple(const FGrapple&) = delete;
    FGrapple& operator=(const FGrapple&) = delete;

    static bool Fit(FFrame& Frame);
    bool Equip(const FFrame& Frame, FResolve Resolve, UMaterialInterface* VertexColorMaterial);
    // Optional, while ready only. Use a new equipment grant to switch back.
    bool FitTreeGrip(const TSharedPtr<TreeGrip::FAttachment>& Grip);
    void Tick(const FFrame& Frame, double Seconds);
    void Raise(bool Up);
    bool Trigger(bool Down);
    // Call before granting another tool the hands. On true the host can
    // stow. On false keep ticking, brake active motion and allow Release.
    bool Handoff(EHandUse Use);
    void Release();
    bool Stow();
    void Clear();

    bool Equipped() const;
    bool Raised() const;
    bool Loaded() const; // Flight or seated. Refuse ordinary stow until release.
    EStage Stage() const;
    ECue LastCue() const;
    uint64 CueSerial() const;
    double PaidMetres() const;
    double SlackMetres() const;
    FVector HeadLocation() const;
    bool MuzzleClear() const;
    bool GripTargets(FVector& Left, FVector& Right, TOptional<FQuat>& Retained) const;

    // Game thread only. Inspect copies the current seat, never a lift rating.
    // Pass its stamp to ClaimLine and the drive's current stamp to WithLine.
    // Borrow the line only within the callback. Never cache its address.
    using FLineUse = TFunctionRef<bool(Ingenuity::LineV1::Line&)>;
    bool InspectSeat(Ingenuity::LineV1::State& Out, FHitResult& First, FSupport& Seat) const;
    bool ClaimLine(const Ingenuity::LineV1::Stamp& Expected, FLineUse Begin);
    // Return false from Use to retire the claim. A drive release also ends
    // the claim even when Use returns true. Stale and nested calls do nothing.
    bool WithLine(const Ingenuity::LineV1::Stamp& Expected, FLineUse Use);
    // Publish only after a completed movement transaction. Display only.
    void Indicate(const Ingenuity::LineV1::Ledger& Accepted);
    bool Claimed() const;
    const Ingenuity::Reel::Report* Assembly() const;
    bool JointPose(const Ingenuity::Reel::Mount& Mount, FTransform& World) const;

private:
    struct FDevice;
    // A movement callback can synchronously clear the equipment on overlap.
    TSharedPtr<FDevice> Device;
};
}

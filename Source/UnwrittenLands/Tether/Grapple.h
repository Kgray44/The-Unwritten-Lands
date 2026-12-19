#pragma once

#include "CoreMinimal.h"

class APawn;
class UMaterialInterface;
struct FHitResult;

namespace Tether
{
// Core supplies the current equipment owner and the final local view.
// Generation must change on a new equipment grant.
struct FFrame
{
    APawn* Pawn = nullptr;
    FVector Eye{}, Forward{}, Muzzle{};
    FQuat Aim = FQuat::Identity;
    uint64 WorldHi = 0, WorldLo = 0, WorldRevision = 0, Player = 0, Generation = 0;
    bool Focused = false, FirstPerson = false;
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

enum class EStage : uint8 { Stowed, Ready, Flight, Seated, Recall };
enum class ECue : uint8 { None, Fired, Blocked, Glanced, Missed, Caught, Released, Lost, Returned };

class FGrapple
{
public:
    FGrapple();
    ~FGrapple();
    FGrapple(const FGrapple&) = delete;
    FGrapple& operator=(const FGrapple&) = delete;

    static bool Fit(FFrame& Frame);
    bool Equip(const FFrame& Frame, FResolve Resolve, UMaterialInterface* VertexColorMaterial);
    void Tick(const FFrame& Frame, double Seconds);
    void Raise(bool Up);
    bool Trigger(bool Down);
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
    bool GripTargets(FVector& Left, FVector& Right) const;

private:
    struct FDevice;
    TUniquePtr<FDevice> Device;
};
}

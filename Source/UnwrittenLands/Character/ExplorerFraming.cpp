#include "ExplorerFraming.h"
#include "ExplorerGear.h"
#include "ExplorerExpression.h"

#include "Engine/LocalPlayer.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UExplorerFraming::PreviewFraming(float DistanceCm, float ShoulderCm, bool bReduceMotion)
{
    Distance = FMath::IsFinite(DistanceCm) ? FMath::Clamp(DistanceCm, 150.f, 600.f) : 0.f;
    Shoulder = FMath::IsFinite(ShoulderCm) ? FMath::Clamp(ShoulderCm, -55.f, 55.f) : 0.f;
    bReduced = bReduceMotion;
}

void UExplorerFraming::CurrentFraming(float DefaultDistanceCm, float& DistanceCm, float& ShoulderCm,
                                      bool& bReduceMotion) const
{
    DistanceCm = Distance > 0.f ? Distance : DefaultDistanceCm;
    ShoulderCm = Shoulder;
    bReduceMotion = bReduced;
}

void UExplorerFraming::ResetFraming()
{
    Distance = Shoulder = 0.f;
    bReduced = false;
    PreviousPawn.Reset();
}

FExplorerFrame UExplorerFraming::Follow(APawn* Walker, float OriginalDistance, FVector OriginalSocket,
                                       bool bFirstPerson, float Delta)
{
    FExplorerFrame Target;
    Target.ArmLength = bFirstPerson ? 0.f : OriginalDistance;
    Target.SocketOffset = bFirstPerson ? FVector(0., 0., 64.) : OriginalSocket;
    const auto* PC = Walker ? Cast<APlayerController>(Walker->GetController()) : nullptr;
    if (!PC || !PC->IsLocalController() || PC->GetLocalPlayer() != GetLocalPlayer())
        return Target;

    if (auto* Gear = Walker->FindComponentByClass<UExplorerGear>(); Gear && Gear->ShowNearBody(bFirstPerson))
    {
        // Keep the eye above the capsule when looking down. A rotated 64 cm
        // socket would orbit the body, placing the boots behind the view.
        const FRotator View = PC->GetControlRotation();
        const FVector Forward = FRotator(0., View.Yaw, 0.).Vector();
        const auto* Capsule = Cast<UCapsuleComponent>(Walker->GetRootComponent());
        const double Limit = Capsule ? FMath::Clamp(Capsule->GetScaledCapsuleRadius()-4., 0.f, 32.f) : 0.f;
        const double Ahead = FMath::Clamp(double(Gear->EyeLead), 0., Limit);
        // Follow the cosmetic change in sitting height only. The view
        // stays inside the capsule. No pitch, yaw or head-socket bob.
        const auto* Expression=Walker->FindComponentByClass<UExplorerExpression>();
        const double Drop=Expression ? Expression->SeatedAmount() : 0.;
        // At full lead the lap lies behind the eye. Retreat inside the
        // capsule with the reach. A page turn never drives the camera.
        const double Reading=Expression ? Expression->ReadingReach() : 0.;
        const double Lead=FMath::Lerp(Ahead,-FMath::Min(10.,Limit),Reading);
        Target.SocketOffset = View.UnrotateVector(FVector(0., 0., 64.-76.*Drop) + Forward*Lead);
    }
    if (!bFirstPerson)
    {
        if (Distance > 0.f) Target.ArmLength = Distance;
        Target.SocketOffset.Y += Shoulder;
    }
    // Preserve instant view toggles. Gliding through the head on return
    // would reveal the mesh before the boom clears it.
    if (bReduced || bFirstPerson || bWasFirst || Walker != PreviousPawn.Get() ||
        !FMath::IsFinite(Delta) || Delta < 0.f)
        Frame = Target;
    else
    {
        const float Alpha = 1.f-FMath::Exp(-Delta*14.f);
        Frame.ArmLength = FMath::Lerp(Frame.ArmLength, Target.ArmLength, Alpha);
        Frame.SocketOffset = FMath::Lerp(Frame.SocketOffset, Target.SocketOffset, Alpha);
    }
    PreviousPawn = Walker;
    bWasFirst = bFirstPerson;
    return Frame;
}

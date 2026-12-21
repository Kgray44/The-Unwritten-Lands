#pragma once

#if WITH_EDITOR
#include "../../Source/UnwrittenLands/Homestead/FieldAccess.h"
#include "Components/BoxComponent.h"

// Optional checks for a first stand at least ten metres away. Run on the
// game thread alongside an ordinary placement. No fabricated positive hits,
// input, registration or writes. Do not retain a ray across a mount.
namespace HomeField::Checks
{
inline bool DistantCut(const AIsland& Island,const ACharacter& Walker,const FRequest& Displayed,
                       const FHitResult& LiveHit,const FResult& Seen)
{
    const auto Now=QueryVisible(Island,Walker,Displayed,LiveHit);
    if (!Now.SamePlacement(Seen) || !AnchorPresent(Island,Now) ||
        FVector::DistSquared(Walker.GetPawnViewLocation(),Now.Sole)<FMath::Square(1000.) ||
        Query(Island,Walker,Displayed).Block!=EBlock::Reach) return false;

    auto Stale=Seen;
    Stale.ContactZ[4]+=1.;
    if (Now.SamePlacement(Stale)) return false;
    Stale=Seen;
    Stale.Digest^=1u;
    if (Now.SamePlacement(Stale)) return false;

    auto Bad=Displayed;
    Bad.Ignore=nullptr;
    if (QueryVisible(Island,Walker,Bad,LiveHit).Block!=EBlock::Denied) return false;
    Bad=Displayed;
    Bad.Height=841.;
    if (QueryVisible(Island,Walker,Bad,LiveHit).Block!=EBlock::Invalid) return false;
    Bad=Displayed;
    Bad.Aim+=Now.Pose.GetUnitAxis(EAxis::Y)*2.;
    if (QueryVisible(Island,Walker,Bad,LiveHit).Block!=EBlock::Missing) return false;
    return !QueryVisible(Island,Walker,Displayed,FHitResult{}).Valid();
}

// After a successful first mount, pass the actual Feet[0] components and
// Supports[0]. Test the physical registration in addition to the record.
inline bool DistantStand(const AIsland& Island,const ACharacter& Walker,const FResult& Seen,
                         const FResult& Installed,const UPrimitiveComponent* Timber,const UBoxComponent* Case)
{
    const auto* Rig=Installed.Ignored.Get();
    if (!Installed.SamePlacement(Seen) || !AnchorPresent(Island,Installed) || !IsValid(Rig) ||
        Rig->GetOwner()!=Walker.GetController() || !IsValid(Timber) || !Timber->IsRegistered() ||
        Timber->GetOwner()!=Rig || !Timber->GetComponentLocation().Equals(Seen.Sole,.01) ||
        !IsValid(Case) || Case->GetOwner()!=Rig || !Case->IsRegistered() || !Case->IsQueryCollisionEnabled() ||
        ControlAccess(Island,Walker,Installed,*Rig,350.)!=EBlock::Reach) return false;

    const FVector Extent(Seen.Half.X,Seen.Half.Y,Seen.Height*.5);
    const FVector Centre=Seen.Sole+FVector(0.,0.,Extent.Z);
    if (!Case->GetScaledBoxExtent().Equals(Extent,.01) ||
        !Case->GetComponentLocation().Equals(Centre,.01) ||
        !Case->GetComponentQuat().Equals(Seen.Pose.GetRotation(),.0001)) return false;
    const FVector Top=Centre+FVector(0.,0.,Extent.Z+1.);
    for (auto Channel : {ECC_Visibility,ECC_Pawn,ECC_Camera})
    {
        FHitResult Hit;
        if (!Island.GetWorld()->LineTraceSingleByChannel(Hit,Top,Centre,Channel) ||
            !Hit.IsValidBlockingHit() || Hit.GetComponent()!=Case) return false;
    }
    return true;
}
}
#endif

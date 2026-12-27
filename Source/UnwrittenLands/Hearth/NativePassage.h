#pragma once

#include "NativeRoom.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"

namespace Hearth
{
// Level, same-floor check for this corner. Traverse still owns movement.
// Construct for a changed preview and again at contact. Supply the actual
// moving assembly, never the local ghost. Embodiment checks the proposed
// seated hand pose. Keep this work off the paint tick.
struct FLevelPassage
{
    const UHomestead& Homes;
    const ACharacter& Walker;
    const Links<FGuid>& Room;
    const AHomeAssembly* MovingPart;
    double ArmReachCm;
    TFunctionRef<bool(int,Box,FVector)> HandFits;

    double ReachCm() const { return ArmReachCm; }
    double RadiusCm() const
    {
        const auto* Cap=Walker.GetCapsuleComponent();
        return Cap && Cap->IsRegistered() ? Cap->GetScaledCapsuleRadius() : 0.;
    }
    bool Hand(int Seat,Box Chair,Point Edge) const
    {
        const auto* Table=Homes.State().Find(Room.Table);
        if (!Table || Table->Kind!=EHomeKind::Table) return false;
        const FVector At=Homes.Island().GetActorLocation()+
            FVector(Edge.X,Edge.Y,Table->At.Z+HomeRules::Height(Table->Kind));
        return HandFits(Seat,Chair,At);
    }

    bool Walk(Point A,Point B,FGuid Moving) const
    {
        const auto* Door=Homes.State().Find(Room.Door);
        const auto* Cap=Walker.GetCapsuleComponent();
        const auto* Movement=Walker.GetCharacterMovement();
        auto* World=Walker.GetWorld();
        const double Length=Distance(A,B);
        if (!Door || !Door->Active || !World || Homes.GetWorld()!=World || !Cap || !Movement ||
            !Movement->IsMovingOnGround() || Walker.bIsCrouched || !(Length<=800.)) return false;
        const float Half=Cap->GetScaledCapsuleHalfHeight();
        if (!(Half>=84.f && Half<=100.f && Half*2.f<HomePhysics::DoorTop)) return false;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(HearthWalk),false,&Walker);
        if (Moving.IsValid())
        {
            const auto* Existing=Homes.State().Find(Moving);
            if (!IsValid(MovingPart) || MovingPart->GetWorld()!=World || !Existing ||
                MovingPart->Piece!=*Existing || (Room.Seat(Moving)<0 && Moving!=Room.Table)) return false;
            Query.AddIgnoredActor(MovingPart);
        }
        // Inspect already preserves the other claim's full standing space.
        // Never ignore a displaced or unfamiliar occupant.
        for (const auto& Use:Homes.Uses)
        {
            if (Room.Seat(Use.Id)<0) continue;
            const auto* Body=Use.Player ? Cast<ACharacter>(Use.Player->GetPawn()) : nullptr;
            if (!IsValid(Body) || !Body->GetActorLocation().Equals(Use.StartPosition,3.)) return false;
            const auto* Peer=Body->GetCapsuleComponent();
            if (!Peer || Peer->GetScaledCapsuleRadius()>RadiusCm() || Peer->GetScaledCapsuleHalfHeight()>Half)
                return false;
            Query.AddIgnoredActor(Body);
        }
        const FVector Floor=Homes.Island().GetActorLocation()+FVector(0,0,Door->At.Z);
        const FVector From=Floor+FVector(A.X,A.Y,Half+2.), To=Floor+FVector(B.X,B.Y,Half+2.);
        const auto Shape=FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Half);
        const auto Channel=Cap->GetCollisionObjectType();
        const FCollisionResponseParams Response(Cap->GetCollisionResponseToChannels());
        if (Length<.01 ? World->OverlapBlockingTestByChannel(From,FQuat::Identity,Channel,Shape,Query,Response) :
            World->SweepTestByChannel(From,To,FQuat::Identity,Channel,Shape,Query,Response)) return false;
        // A clear volume alone could span a missing plank. Sample support
        // at both landings and every half capsule radius across the lane.
        const int Steps=Length<.01 ? 0 : FMath::CeilToInt(Length/FMath::Max(10.,RadiusCm()*.5));
        for (int I=0;I<=Steps;++I)
        {
            const FVector At=FMath::Lerp(From,To,Steps ? double(I)/Steps : 0.)-FVector(0,0,Half+2.);
            FHitResult Hit;
            if (!World->LineTraceSingleByChannel(Hit,At+FVector(0,0,5),At-FVector(0,0,5),Channel,Query,Response) ||
                !Hit.IsValidBlockingHit() || !Movement->IsWalkable(Hit) ||
                Cast<APawn>(Hit.GetActor()) || Hit.ImpactPoint.ContainsNaN()) return false;
        }
        return true;
    }
};
}

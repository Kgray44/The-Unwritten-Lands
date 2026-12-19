#include "Homestead.h"
#include "HomeRules.h"
#include "../Hydrology/WaterQuery.h"
#include "../Equipment/FieldCamera.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

TOptional<FHomeMount> UHomestead::FindMount(const AHorizonController& Builder,FGuid Focus) const
{
    if (!Focus.IsValid() || !CollisionReady() || InUse.IsBound()) return {};
    const auto* Selected=Ledger.Find(Focus);
    if (!Selected || !HomeRules::Post(Selected->Kind) || Selected->Kind==EHomeKind::Dock) return {};

    // The focused bay can be either end. Prefer its +Y neighbour on a long
    // platform. Never use insertion order as orientation or as a tie-break.
    FGuid Positive,Negative;
    for (const auto& P : Ledger.Pieces)
    {
        if (P.Turn!=Selected->Turn || !HomeRules::Post(P.Kind) || P.Kind==EHomeKind::Dock) continue;
        const FVector Delta=Selected->Local(P.At);
        const int Side=HomePhysics::BaySide(Delta.X,Delta.Y,Delta.Z);
        if (!Side) continue;
        auto& Neighbour=Side>0 ? Positive : Negative;
        if (Neighbour.IsValid()) return {}; // ambiguous overlap
        Neighbour=P.Id;
    }
    if (Positive.IsValid() && ClearMount(Builder,Ledger.World,Ledger.Serial,Focus,Positive))
        return FHomeMount{Ledger.World,Focus,Positive,Ledger.Serial};
    if (Negative.IsValid() && ClearMount(Builder,Ledger.World,Ledger.Serial,Negative,Focus))
        return FHomeMount{Ledger.World,Negative,Focus,Ledger.Serial};
    return {};
}

// A rig is installed in the same authority operation that checks this query.
// The rig owner binds InUse for both entities before accepting any work.
bool UHomestead::ClearMount(const AHorizonController& Builder,FGuid World,int32 Serial,FGuid Left,FGuid Right) const
{
    if (!GetOwner()->HasAuthority() || !GetWorld() || GetWorld()->GetNetMode()!=NM_Standalone ||
        !UHomeBuilder::Offers(EHomeKind::Deck) || Island().IsShowcase() ||
        !CollisionReady() || Ledger.World!=World || Ledger.Serial!=Serial ||
        !Builder.IsLocalController() || Builder.GetWorld()!=GetWorld() || !Builder.GetCharacter() ||
        !Builder.GetCharacter()->GetCharacterMovement()->IsMovingOnGround() || Left==Right || InUse.IsBound()) return false;
    if (const auto* Kit=Builder.GetCharacter()->FindComponentByClass<UFieldCamera>();
        Kit && (Kit->CameraPhase()!=0 || Kit->HasFieldPreview())) return false;
    const auto* A=Ledger.Find(Left);
    const auto* B=Ledger.Find(Right);
    if (!A || !B || A->Builder!=Host() || B->Builder!=Host() || A->Turn!=B->Turn ||
        !HomeRules::Post(A->Kind) || !HomeRules::Post(B->Kind) ||
        A->Kind==EHomeKind::Dock || B->Kind==EHomeKind::Dock) return false;
    const auto Delta=A->Local(B->At);
    if (HomePhysics::BaySide(Delta.X,Delta.Y,Delta.Z)!=1) return false;
    const FVector Origin=Island().GetActorLocation();
    const FVector Centre=Origin+A->Point(0,180,0);
    const FVector Eye=Builder.GetPawn()->GetPawnViewLocation();
    if (FVector::DistSquared(Eye,Centre)>520.*520.) return false;
    const FCollisionQueryParams Sight(SCENE_QUERY_STAT(HomesteadMount),false,Builder.GetPawn());
    if (GetWorld()->LineTraceTestByChannel(Eye,Centre+FVector(0,0,50),ECC_Visibility,Sight)) return false;
    for (const auto& P : Ledger.Pieces)
        if (HomeRules::IntersectsRig(P,*A,*B)) return false;
    return ClearMachineSpace(*A);
}

bool UHomestead::ClearMachineSpace(const FHomePiece& LeftBay) const
{
    // Keep the query 1 cm above the deck, with 10 cm around the plinth.
    constexpr double Half=HomePhysics::RigHeight*.5;
    const FVector Centre=Island().GetActorLocation()+LeftBay.Point(0,180,Half+1.);
    return !GetWorld()->OverlapBlockingTestByChannel(Centre,LeftBay.Facing().Quaternion(),
        ECC_Pawn,FCollisionShape::MakeBox(FVector(HomePhysics::RigHalfX,HomePhysics::RigHalfY,Half)));
}

// Feasibility only. Driftwood owns the boarding, craft pose and ongoing hull
// response. A positive result is not a reservation or permission to spawn.
bool UHomestead::Mooring(FGuid World,int32 Serial,FGuid Dock,FTransform& Launch) const
{
    if (!CollisionReady() || Ledger.World!=World || Ledger.Serial!=Serial) return false;
    const auto* P=Ledger.Find(Dock);
    if (!P || P->Kind!=EHomeKind::Dock) return false;
    const FVector Origin=Island().GetActorLocation();
    const auto Facing=P->Facing();
    double Surface=0.;
    // Check the whole approach separately from the dock's dry collision.
    if (GetWorld()->OverlapBlockingTestByChannel(Origin+P->Point(112,0,110),Facing.Quaternion(),ECC_Pawn,
        FCollisionShape::MakeBox(FVector(62,70,108)))) return false;
    for (int X=-1;X<=1;++X) for (int Y=-5;Y<=5;++Y)
    {
        const auto Sample=Confluence::At(Island(),Origin+P->Point(332.5+52.5*X,50.*Y,0));
        if (Sample.World!=World || !Sample.SurfaceM.IsSet() || Sample.DepthM<.30) return false;
        const double Z=Sample.SurfaceM.GetValue()*100.;
        if (Origin.Z+P->At.Z-Z>100. || Z>=Origin.Z+P->At.Z) return false;
        if (X==0 && Y==0) Surface=Z;
    }
    FVector Centre=Origin+P->Point(332.5,0,0);
    Centre.Z=Surface;
    if (GetWorld()->OverlapBlockingTestByChannel(Centre+FVector(0,0,90),Facing.Quaternion(),ECC_Pawn,
        FCollisionShape::MakeBox(FVector(52.5,250,118)))) return false;
    Launch=FTransform(FRotator(0.,Facing.Yaw+90.,0.),Centre);
    return true;
}

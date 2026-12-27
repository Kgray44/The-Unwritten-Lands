#include "WindfallUE.h"
#include "../Horizon.h"
#include "../Character/ExplorerCrouch.h"
#include "../Character/ExplorerExpression.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace Traverse
{
namespace
{
// Private to the standalone field trial. Never register a network mode.
constexpr uint8 TrialMode=73;
uint64 Revision(const AIsland& Land)
{
    return Land.AuthoredRevision>0 ? (uint64(uint32(Land.AuthoredRevision))<<32)|Land.Digest : 0;
}
uint64 HitKey(const FHitResult& Hit)
{
    return (uint64(Hit.GetComponent()->GetUniqueID())<<32)|uint32(Hit.Item);
}
bool Still(const UPrimitiveComponent* Part)
{
    return IsValid(Part) && Part->IsRegistered() && !Part->IsSimulatingPhysics() &&
        Part->IsQueryCollisionEnabled() && Part->GetComponentVelocity().IsNearlyZero();
}
bool Same(const FHitResult& Hit,const UPrimitiveComponent* Part,int32 Item)
{
    return Hit.IsValidBlockingHit() && Hit.GetComponent()==Part && Hit.Item==Item;
}
}

FVector FWindfallBody::Point(Offset P) const
{
    return Origin+Forward*P.Forward+FVector::UpVector*P.Up;
}

bool FWindfallBody::Footing(FVector Centre,bool CheckEdges) const
{
    if (!Land.Ready || Land.WorldId!=World || !Still(Floor.Get()) ||
        !Floor->GetComponentTransform().Equals(FloorAt,.01)) return false;
    auto* Movement=Walker.GetCharacterMovement();
    const auto* Capsule=Walker.GetCapsuleComponent();
    FFindFloorResult Ground;
    Movement->FindFloor(Centre,Ground,false);
    if (!Ground.IsWalkableFloor() || !Same(Ground.HitResult,Floor.Get(),FloorItem) ||
        Ground.FloorDist<-.1 || Ground.FloorDist>5.) return false;
    const FVector Feet=Centre-FVector::UpVector*Capsule->GetScaledCapsuleHalfHeight();
    const FVector Side=FVector::UpVector^Forward;
    const double R=Capsule->GetScaledCapsuleRadius();
    const FVector Samples[]={Feet,Feet+Forward*R,Feet-Forward*R,Feet+Side*R,Feet-Side*R};
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(TraverseFloor),false,&Walker);
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    for (int I=0; I<(CheckEdges ? 5 : 1); ++I)
    {
        FHitResult Hit;
        const FVector Span=FVector::UpVector*(R+6.);
        if (!Walker.GetWorld()->LineTraceSingleByChannel(Hit,Samples[I]+Span,Samples[I]-Span,
            Capsule->GetCollisionObjectType(),Query,Responses) || !Same(Hit,Floor.Get(),FloorItem) ||
            !Movement->IsWalkable(Hit)) return false;
        const auto Water=Land.WaterAt(Hit.ImpactPoint,Walker.GetWorld()->GetTimeSeconds());
        if (Water.Valid && Water.SurfaceZ>=Hit.ImpactPoint.Z) return false;
    }
    return true;
}

Approach FWindfallBody::Measure()
{
    Approach A;
    auto* Movement=Walker.GetCharacterMovement();
    const auto* Capsule=Walker.GetCapsuleComponent();
    if (Driving || !Movement || !Capsule || !Walker.HasAuthority() || PC.GetPawn()!=&Walker ||
        Walker.GetNetMode()!=NM_Standalone || !Land.Ready || !Land.WorldId.IsValid() ||
        Land.IsShowcase() || !Movement->IsMovingOnGround() || !Movement->CurrentFloor.IsWalkableFloor())
        return A;
    const auto& Ground=Movement->CurrentFloor.HitResult;
    if (!Still(Ground.GetComponent())) return A;
    Floor=Ground.GetComponent();
    FloorItem=Ground.Item;
    FloorAt=Floor->GetComponentTransform();
    World=Land.WorldId;
    Origin=Walker.GetActorLocation();
    Forward=Walker.GetActorForwardVector().GetSafeNormal2D();
    A.Radius=Capsule->GetScaledCapsuleRadius();
    A.HalfHeight=Capsule->GetScaledCapsuleHalfHeight();
    A.Step=Movement->MaxStepHeight;
    A.WalkableZ=Movement->GetWalkableFloorZ();
    A.Speed=Movement->Velocity.Size2D();
    A.ForwardSpeed=Movement->Velocity|Forward;
    A.WalkLimit=PC.WalkSpeed;
    A.Busy=Hand(Expression.OccupiedHands());
    A.Permitted=Permitted;
    A.Grounded=Footing(Origin,true);
    if (!A.Grounded || !A.Permitted || A.Busy!=Hand::None) return A;

    const FCollisionQueryParams Query(SCENE_QUERY_STAT(TraverseApproach),false,&Walker);
    const FCollisionResponseParams Responses(Capsule->GetCollisionResponseToChannels());
    const auto Channel=Capsule->GetCollisionObjectType();
    auto Trace=[&](FHitResult& Hit,FVector From,FVector To)
    {
        return Walker.GetWorld()->LineTraceSingleByChannel(Hit,From,To,Channel,Query,Responses) &&
            Hit.IsValidBlockingHit();
    };
    FHitResult Front;
    if (!Walker.GetWorld()->SweepSingleByChannel(Front,Origin,Origin+Forward*90.,FQuat::Identity,Channel,
        Capsule->GetCollisionShape(),Query,Responses) || !Front.IsValidBlockingHit() ||
        !Still(Front.GetComponent()) || (Front.ImpactNormal|Forward)>-.8 ||
        !Front.GetComponent()->ComponentHasTag(TEXT("Traverse.Windfall"))) return A;
    Log=Front.GetComponent();
    LogItem=Front.Item;
    LogAt=Log->GetComponentTransform();
    A.Face=(Front.ImpactPoint-Origin)|Forward;
    const double Feet=-A.HalfHeight-Movement->CurrentFloor.FloorDist;
    FHitResult Top,Back,Exit;
    if (!Trace(Top,Point({A.Face+4.,Feet+120.}),Point({A.Face+4.,Feet})) ||
        !Same(Top,Log.Get(),LogItem) || !Movement->IsWalkable(Top)) return A;
    A.Rise=Top.ImpactPoint.Z-Origin.Z-Feet;
    const double Mid=Feet+A.Rise*.5;
    if (!Trace(Back,Point({A.Face+92.,Mid}),Point({A.Face,Mid})) ||
        !Same(Back,Log.Get(),LogItem) || (Back.ImpactNormal|Forward)<.8) return A;
    A.Thickness=((Back.ImpactPoint-Origin)|Forward)-A.Face;
    const double X=Route::Distance(A);
    if (!Trace(Exit,Point({X,Feet+120.}),Point({X,Feet-A.Step-5.}))) return A;
    if (!Same(Exit,Floor.Get(),FloorItem))
    {
        A.ExitOccupied=true;
        return A;
    }
    if (!Movement->IsWalkable(Exit)) return A;
    A.ExitHeight=Exit.ImpactPoint.Z-Origin.Z+A.HalfHeight+2.15;
    A.ExitNormalZ=Exit.ImpactNormal.Z;
    A.Stable=true;
    A.Supported=Footing(Point({X,A.ExitHeight}),true);
    A.Seen={Revision(Land),HitKey(Front),HitKey(Exit)};
    return A;
}

bool FWindfallBody::Clear(Offset A, Offset B) const
{
    const auto* Capsule=Walker.GetCapsuleComponent();
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(TraverseSweep),false,&Walker);
    return !Walker.GetWorld()->SweepTestByChannel(Point(A),Point(B),FQuat::Identity,
        Capsule->GetCollisionObjectType(),Capsule->GetCollisionShape(),Query,
        FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()));
}

bool FWindfallBody::Valid(const Route& Path) const
{
    const auto* Capsule=Walker.GetCapsuleComponent();
    const auto* Anim=Walker.GetMesh() ? Walker.GetMesh()->GetAnimInstance() : nullptr;
    return Permitted && PC.GetPawn()==&Walker && Walker.HasAuthority() && Land.WorldId==World &&
        Land.Ready && Revision(Land)==Path.Start.Seen.World && Still(Log.Get()) &&
        Log->GetComponentTransform().Equals(LogAt,.01) && !Walker.GetAttachParentActor() &&
        !Walker.IsPlayingRootMotion() && Anim && !Anim->IsAnyMontagePlaying() &&
        !ExplorerCrouch::Lowered(&Walker) && !Expression.OccupiedHands() &&
        Expression.Expression.Gesture==EExplorerGesture::Idle &&
        Capsule->GetScaledCapsuleRadius()==Path.Start.Radius &&
        Capsule->GetScaledCapsuleHalfHeight()==Path.Start.HalfHeight &&
        Footing(Point(Path.At(Route::Segments)),true);
}

bool FWindfallBody::At(Offset P) const
{
    const auto* Movement=Walker.GetCharacterMovement();
    return Movement && Walker.GetActorLocation().Equals(Point(P),.1) &&
        PC.GetPawn()==&Walker && Land.WorldId==World &&
        (Driving ? Movement->MovementMode==MOVE_Custom && Movement->CustomMovementMode==TrialMode
                 : Movement->IsMovingOnGround());
}

bool FWindfallBody::Begin()
{
    auto* Movement=Walker.GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->SetMovementMode(MOVE_Custom,TrialMode);
    Driving=Movement->MovementMode==MOVE_Custom && Movement->CustomMovementMode==TrialMode;
    return Driving;
}

bool FWindfallBody::Move(Offset A, Offset B)
{
    if (!Driving || !At(A)) return false;
    FHitResult Hit;
    Walker.GetCharacterMovement()->SafeMoveUpdatedComponent(Point(B)-Walker.GetActorLocation(),
        Walker.GetActorQuat(),true,Hit);
    return !Hit.bBlockingHit && At(B);
}

bool FWindfallBody::Finish(bool Back)
{
    if (!Footing(Walker.GetActorLocation(),true) || (!Back && !Permitted)) return false;
    auto* Movement=Walker.GetCharacterMovement();
    Movement->StopMovementImmediately();
    Movement->SetMovementMode(MOVE_Walking);
    if (Movement->IsMovingOnGround() && !Movement->CurrentFloor.IsWalkableFloor())
        Movement->SetMovementMode(MOVE_Falling);
    Driving=false;
    return Movement->IsMovingOnGround() && Movement->CurrentFloor.IsWalkableFloor();
}

void FWindfallBody::Release()
{
    auto* Movement=Walker.GetCharacterMovement();
    if (Driving && Movement && Movement->MovementMode==MOVE_Custom && Movement->CustomMovementMode==TrialMode)
    {
        // Never launch the walker with last frame's presentation velocity.
        Movement->StopMovementImmediately();
        Movement->SetMovementMode(MOVE_Falling);
    }
    Driving=false;
}
}

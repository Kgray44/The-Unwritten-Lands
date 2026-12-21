#pragma once

#include "../Horizon.h"
#include "../Hydrology/WaterQuery.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

// Synchronous, read-only. Supply host-derived dimensions, never client bounds.
// Query again on submit and compare SamePlacement before acquiring support.
// Core owns rights/lifetime. The rig owner checks its internal parts and swept
// lines even on moves where its own collision must be ignored.
namespace HomeField
{
enum class EBed : uint8 { Ground, Rock, Structure };
enum class EBlock : uint8
{
    Unavailable, Invalid, Footing, Reach, Missing, Wet, Grade, Unstable,
    Mixed, Denied, Occupied, Obstructed, None
};

struct FPermit
{
    FGuid Entity;
    int32 Revision=0;
};

struct FRequest
{
    FVector Aim=FVector::ZeroVector; // World cm at ground impact
    double Yaw=0.; // Degrees, +X into the device
    FVector2D Half=FVector2D::ZeroVector;
    double Height=0.; // Above the level bed
    FVector Access=FVector::ZeroVector; // Local cm from the level bed
    const AActor* Ignore=nullptr; // Only the caller's own rig on move
    FVector2D Mass=FVector2D::ZeroVector; // Gravity projection in the footprint
    // Optional owner-supplied proof for a specific load-bearing structure.
    // Unknown actors, props and unregistered decks are never promoted by tag.
    bool (*Structure)(const AIsland&,const ACharacter&,const FHitResult&,const FRequest&,FPermit&)=nullptr;
};

struct FResult
{
    EBlock Block=EBlock::Unavailable;
    EBed Bed=EBed::Ground;
    FVector Sole=FVector::ZeroVector; // Level base top, highest contact + 5 cm
    FTransform Pose=FTransform::Identity;
    double LowZ=0.,HighZ=0.,Drop[4]{}; // --, -+, +-, ++ in yaw-local X,Y
    FVector2D Half=FVector2D::ZeroVector,Mass=FVector2D::ZeroVector;
    double Height=0.;
    FVector Access=FVector::ZeroVector;
    FGuid World;
    FPermit Support;
    uint32 Digest=0;
    int32 Recipe=0,Forest=0,Revision=0,Instance=INDEX_NONE;
    TWeakObjectPtr<const ACharacter> Walker;
    TWeakObjectPtr<const AActor> Ignored;
    TWeakObjectPtr<const UPrimitiveComponent> Surface;
    FTransform Frame=FTransform::Identity;
    double ContactZ[9]{};

    bool Valid() const { return Block==EBlock::None && Walker.IsValid() && Surface.IsValid(); }
    bool SameSupport(const FResult& B) const
    {
        return Valid() && B.Valid() && World==B.World && Digest==B.Digest && Recipe==B.Recipe &&
            Forest==B.Forest && Revision==B.Revision && Bed==B.Bed && Surface==B.Surface &&
            Instance==B.Instance && Frame.Equals(B.Frame,.0001) &&
            Support.Entity==B.Support.Entity && Support.Revision==B.Support.Revision;
    }
    bool SamePlacement(const FResult& B) const
    {
        if (!SameSupport(B) || Walker!=B.Walker || Ignored!=B.Ignored || Half!=B.Half ||
            Mass!=B.Mass || Height!=B.Height || Access!=B.Access ||
            !Sole.Equals(B.Sole,.25) || !Pose.GetRotation().Equals(B.Pose.GetRotation(),.0001)) return false;
        for (int32 I=0;I<9;++I) if (FMath::Abs(ContactZ[I]-B.ContactZ[I])>.25) return false;
        return true;
    }
    const TCHAR* Why() const
    {
        switch (Block)
        {
        case EBlock::None: return Valid() ? TEXT("") : TEXT("Support changed");
        case EBlock::Invalid: return TEXT("Check the device footprint");
        case EBlock::Footing: return TEXT("Stand on firm ground");
        case EBlock::Reach: return TEXT("Step closer");
        case EBlock::Missing: return TEXT("Find a solid surface");
        case EBlock::Wet: return TEXT("Move away from water");
        case EBlock::Grade: return TEXT("Find a gentler slope");
        case EBlock::Unstable: return TEXT("The feet cannot reach here");
        case EBlock::Mixed: return TEXT("Keep all feet on one support");
        case EBlock::Denied: return TEXT("This surface cannot support the device");
        case EBlock::Occupied: return TEXT("Clear the footprint first");
        case EBlock::Obstructed: return TEXT("Keep the controls in reach");
        default: return TEXT("Wait for the island");
        }
    }
};

namespace Detail
{
inline EBlock Contact(const AIsland& Island,const ACharacter& Player,const FRequest& R,
                      const FHitResult& Hit,bool First,FResult& Out)
{
    const auto* Part=Hit.GetComponent();
    if (!Hit.IsValidBlockingHit() || !IsValid(Part) || !Part->IsRegistered() ||
        !Part->IsQueryCollisionEnabled() || Part->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        Hit.ImpactPoint.ContainsNaN() || Hit.ImpactNormal.ContainsNaN() || !Hit.ImpactNormal.IsNormalized())
        return EBlock::Missing;
    if (Hit.ImpactNormal.Z<.85) return EBlock::Grade;
    if (!First && Part!=Out.Surface.Get()) return EBlock::Mixed;

    // One clock and one terrain/water sample. No flat sea-level estimate.
    FVector Normal=FVector::ZeroVector;
    const auto Sample=Island.SampleContact(Hit.ImpactPoint,&Normal);
    const auto Water=Confluence::FromEnvironment(Island.WorldId,Sample);
    if (Water.Body==Confluence::EBody::Outside) return EBlock::Missing;
    if (Water.Body!=Confluence::EBody::Dry) return EBlock::Wet;
    const double Above=Hit.ImpactPoint.Z-Sample.FloorZ;
    if (Above< -2.) return EBlock::Missing;

    auto Frame=Part->GetComponentTransform();
    if (Hit.GetActor()==&Island && Part->IsA<UGenesisTerrain>())
    {
        const FVector Up=Island.GetActorTransform().TransformVectorNoScale(Normal);
        if (!Up.IsNormalized() || FMath::Abs(Above)>2. || (Up|Hit.ImpactNormal)<.98)
            return EBlock::Missing;
    }
    else if (Hit.GetActor()==&Island)
    {
        const auto* Stones=Cast<UInstancedStaticMeshComponent>(Part);
        if (!Stones || !Island.Boulder || Stones->GetStaticMesh()!=Island.Boulder.Get() ||
            Hit.Item<0 || !Stones->GetInstanceTransform(Hit.Item,Frame,true)) return EBlock::Denied;
        if (!First && Out.Instance!=Hit.Item) return EBlock::Mixed;
        Out.Instance=Hit.Item;
        Out.Bed=EBed::Rock;
    }
    else
    {
        FPermit Permit;
        if (!R.Structure || !R.Structure(Island,Player,Hit,R,Permit) ||
            !Permit.Entity.IsValid() || Permit.Revision<=0) return EBlock::Denied;
        if (!First && (Out.Support.Entity!=Permit.Entity || Out.Support.Revision!=Permit.Revision))
            return EBlock::Mixed;
        Out.Support=Permit;
        Out.Bed=EBed::Structure;
    }
    if (!Frame.IsValid() || Frame.GetMinimumAxisScale()<=0.) return EBlock::Missing;
    if (!First && !Out.Frame.Equals(Frame,.0001)) return EBlock::Mixed;
    Out.Surface=Part;
    Out.Frame=Frame;
    return EBlock::None;
}

// Do not rely on the player's collision profile responding to a Pawn
// query. Test the upright character capsule in the yaw-only device frame.
inline bool Beside(const UCapsuleComponent& Body,const FResult& P)
{
    const auto C=P.Pose.InverseTransformPosition(Body.GetComponentLocation());
    const double Radius=Body.GetScaledCapsuleRadius();
    const double Axis=Body.GetScaledCapsuleHalfHeight()-Radius;
    if (!(Radius>0. && Axis>=0.) || C.ContainsNaN() || Body.GetUpVector().Z<.9999) return false;
    const double DX=FMath::Max(0.,FMath::Abs(C.X)-P.Half.X);
    const double DY=FMath::Max(0.,FMath::Abs(C.Y)-P.Half.Y);
    const double DZ=FMath::Max3(0.,C.Z-Axis-P.Height,P.LowZ-P.Sole.Z-C.Z-Axis);
    return DX*DX+DY*DY+DZ*DZ>Radius*Radius;
}

// Include the builder. Only the exact support may touch the adjustable feet.
// In particular a second stone in the same instance batch is an obstacle.
inline bool Clear(const UWorld& Scene,const FCollisionQueryParams& Filter,const FResult& P)
{
    const FQuat Rotation=P.Pose.GetRotation();
    const double Split=P.HighZ+.5;
    const double Top=P.Sole.Z+P.Height;
    const double Bottom=P.LowZ-.25;
    const auto Box=[&](double Z)
    {
        return FCollisionShape::MakeBox(FVector(P.Half.X,P.Half.Y,Z*.5));
    };
    const auto Centre=[&](double A,double B){return FVector(P.Sole.X,P.Sole.Y,(A+B)*.5);};
    TArray<FOverlapResult> Hits;
    for (auto Channel : {ECC_Pawn,ECC_Visibility,ECC_Camera})
    {
        if (Scene.OverlapBlockingTestByChannel(Centre(Split,Top),Rotation,Channel,Box(Top-Split),Filter))
            return false;
        Hits.Reset();
        Scene.OverlapMultiByChannel(Hits,Centre(Bottom,Split),Rotation,Channel,Box(Split-Bottom),Filter);
        for (const auto& Hit : Hits)
        {
            if (!Hit.bBlockingHit) continue;
            if (Hit.GetComponent()!=P.Surface.Get() ||
                (P.Instance!=INDEX_NONE && Hit.GetItemIndex()!=P.Instance)) return false;
        }
    }
    return true;
}

inline FResult Survey(const AIsland& Island,const ACharacter& Player,const FRequest& R,
                      const FHitResult* Visible)
{
    FResult Out;
    if (!IsInGameThread() || !IsValid(&Island) || !Island.Ready || Island.IsShowcase() ||
        !Island.WorldId.IsValid() || !IsValid(&Player) || !Island.GetWorld() ||
        Player.GetWorld()!=Island.GetWorld()) return Out;
    const auto Fail=[](EBlock Block){ FResult Bad; Bad.Block=Block; return Bad; };
    const auto* Move=Player.GetCharacterMovement();
    const auto* Body=Player.GetCapsuleComponent();
    if (!IsValid(Move) || !Move->IsMovingOnGround() || !IsValid(Body) || !Body->IsRegistered() ||
        !Body->IsQueryCollisionEnabled()) return Fail(EBlock::Footing);
    constexpr double Reach=420.;
    if (R.Aim.ContainsNaN() || !FMath::IsFinite(R.Yaw) || R.Access.ContainsNaN() ||
        !(R.Half.X>1. && R.Half.X<=Reach && R.Half.Y>1. && R.Half.Y<=Reach &&
          R.Height>0. && R.Height<=Reach*2. && FMath::Abs(R.Mass.X)<=R.Half.X-1. &&
          FMath::Abs(R.Mass.Y)<=R.Half.Y-1. && FMath::Abs(R.Access.X)<=R.Half.X &&
          FMath::Abs(R.Access.Y)<=R.Half.Y && R.Access.Z>=0. && R.Access.Z<=R.Height))
        return Fail(EBlock::Invalid);

    const FVector Eye=Player.GetPawnViewLocation();
    if (Eye.ContainsNaN() || (!Visible && FVector::DistSquared(Eye,R.Aim)>FMath::Square(Reach+36.)))
        return Fail(EBlock::Reach);
    UWorld& Scene=*Island.GetWorld();
    FCollisionQueryParams Filter(SCENE_QUERY_STAT(FieldSupport),false);
    if (R.Ignore)
    {
        if (!IsValid(R.Ignore) || R.Ignore->GetWorld()!=&Scene || R.Ignore->IsA<APawn>() ||
            R.Ignore->IsA<AIsland>()) return Fail(EBlock::Invalid);
        Filter.AddIgnoredActor(R.Ignore);
    }
    const FQuat Turn=FRotator(0.,FRotator::NormalizeAxis(R.Yaw),0.).Quaternion();
    if (Visible)
    {
        auto* PC=Cast<APlayerController>(Player.GetController());
        const auto* Part=Visible->GetComponent();
        if (Island.GetNetMode()!=NM_Standalone || !Island.HasAuthority() || !Player.HasAuthority() ||
            !IsValid(PC) || !PC->IsLocalController() || !PC->GetLocalPlayer() || PC->IsPaused() ||
            PC->GetPawn()!=&Player || PC->GetViewTarget()!=&Player || R.Structure || !R.Ignore ||
            R.Ignore->GetOwner()!=PC || !IsValid(R.Ignore->GetRootComponent()) ||
            !R.Ignore->GetRootComponent()->IsRegistered()) return Fail(EBlock::Denied);
        // The only snap is onto the pulley plane (35 cm). Allow the existing
        // quarter-centimetre per-axis release drift when rechecking the cut.
        if (!Visible->IsValidBlockingHit() || Visible->GetActor()!=&Island ||
            !IsValid(Part) || !Part->IsRegistered() || !Part->IsQueryCollisionEnabled() ||
            Part->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
            Visible->ImpactPoint.ContainsNaN() || Visible->TraceStart.ContainsNaN())
            return Fail(EBlock::Missing);
        const FVector Shift=Turn.UnrotateVector(R.Aim-Visible->ImpactPoint);
        if (FMath::Abs(Shift.X)>35.36 || FMath::Abs(Shift.Y)>.36 || FMath::Abs(Shift.Z)>.5)
            return Fail(EBlock::Missing);
    }
    Out.World=Island.WorldId;
    Out.Recipe=Island.Recipe.Version;
    Out.Forest=Island.Recipe.ForestVersion;
    Out.Revision=Island.AuthoredRevision;
    Out.Digest=Island.Digest;
    Out.Walker=&Player;
    Out.Ignored=R.Ignore;
    Out.Height=R.Height;
    Out.Half=R.Half;
    Out.Mass=R.Mass;
    Out.Access=R.Access;
    // Sample the centre, edge midpoints and all four bearing feet. Probe
    // vertically at the requested XY, never search for a different patch.
    int32 Count=0;
    const FVector Span(0.,0.,32.);
    for (int32 X=-1;X<=1;++X) for (int32 Y=-1;Y<=1;++Y)
    {
        const FVector Probe=R.Aim+Turn.RotateVector({X*R.Half.X,Y*R.Half.Y,0.});
        FHitResult Hit;
        if (!Scene.LineTraceSingleByChannel(Hit,Probe+Span,Probe-Span,ECC_Pawn,Filter))
            return Fail(EBlock::Missing);
        const auto Block=Detail::Contact(Island,Player,R,Hit,Count==0,Out);
        if (Block!=EBlock::None) return Fail(Block);
        if (Visible && !Count && (Out.Surface.Get()!=Visible->GetComponent() ||
            (Out.Bed==EBed::Rock && Out.Instance!=Visible->Item))) return Fail(EBlock::Mixed);
        const double Z=Hit.ImpactPoint.Z;
        Out.LowZ=Count ? FMath::Min(Out.LowZ,Z) : Z;
        Out.HighZ=Count ? FMath::Max(Out.HighZ,Z) : Z;
        Out.ContactZ[Count++]=Z;
        if (Out.HighZ-Out.LowZ>12.) return Fail(EBlock::Unstable);
    }
    Out.Sole=FVector(R.Aim.X,R.Aim.Y,Out.HighZ+5.);
    Out.Pose=FTransform(Turn,Out.Sole);
    for (int32 I=0;I<4;++I) Out.Drop[I]=Out.Sole.Z-Out.ContactZ[(I/2)*6+(I%2)*2];
    const FVector Handle=Out.Pose.TransformPosition(R.Access);
    if (!Visible && (FVector::DistSquared(Eye,Out.Sole)>Reach*Reach ||
                     FVector::DistSquared(Eye,Handle)>Reach*Reach))
        return Fail(EBlock::Reach);
    if (!Detail::Beside(*Body,Out) || !Detail::Clear(Scene,Filter,Out)) return Fail(EBlock::Occupied);
    Filter.AddIgnoredActor(&Player);
    // A visual gap through a slatted fence need not fit a hand.
    if (Scene.LineTraceTestByChannel(Eye,Handle,ECC_Visibility,Filter) ||
        Scene.SweepTestByChannel(Eye,Handle,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeSphere(4.f),Filter)) return Fail(EBlock::Obstructed);
    Out.Block=EBlock::None;
    return Out;
}
}

inline FResult Query(const AIsland& Island,const ACharacter& Player,const FRequest& R)
{
    return Detail::Survey(Island,Player,R,nullptr);
}

// Engineering only. The caller traces from the current host view, repeats
// that trace on submit and validates the displayed site with the live hit.
// No distance, transform or hit from an input message grants permission.
inline FResult QueryVisible(const AIsland& Island,const ACharacter& Player,const FRequest& R,
                            const FHitResult& CurrentHit)
{
    return Detail::Survey(Island,Player,R,&CurrentHit);
}
}

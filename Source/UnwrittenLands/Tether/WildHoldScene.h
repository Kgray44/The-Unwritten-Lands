#pragma once

#include "WildHold.h"
#include "Grapple.h"
#include "Shot.h"
#include "../Horizon.h"
#include "../Verdant/Biosphere/Woodland.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"

namespace Tether::WildHold
{
enum class ESurface { Unknown, Stem, Stone };
struct FWitness
{
    ESurface Kind=ESurface::Unknown;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Group;
    TWeakObjectPtr<UStaticMesh> Mesh;
    FGuid World{};
    uint32 Digest=0;
    int32 Revision=0,Item=INDEX_NONE,Face=INDEX_NONE;
    FTransform Pose=FTransform::Identity;
    FVector Local{},Impact{},Normal{},Incoming{};
    Id Population=0,Stem=0;
    double RadiusCm=0.,HalfShaftCm=0.,CentreHeightCm=0.;
    unsigned Form=0;

    bool Same(const FWitness& Other) const
    {
        return Kind!=ESurface::Unknown && Kind==Other.Kind && Group.IsValid() && Group==Other.Group &&
            Mesh.IsValid() && Mesh==Other.Mesh && World==Other.World && Digest==Other.Digest &&
            Revision==Other.Revision && Item==Other.Item && Face==Other.Face &&
            Pose.Equals(Other.Pose,.00001) && Local.Equals(Other.Local,.001) &&
            Impact.Equals(Other.Impact,.001) && Normal.Equals(Other.Normal,.00001) &&
            Incoming.Equals(Other.Incoming,.00001) && Population==Other.Population &&
            Stem==Other.Stem && Form==Other.Form && RadiusCm==Other.RadiusCm &&
            HalfShaftCm==Other.HalfShaftCm && CentreHeightCm==Other.CentreHeightCm;
    }
};

inline Point ToPoint(const FVector& V) {return {V.X,V.Y,V.Z};}

struct FReadback
{
    const TCHAR* Stage=TEXT("authority");
    unsigned Form=0;
    double RadiusError=-1.,Height=-1.,ImpactGap=-1.;
    int32 PhysicalItem=INDEX_NONE;
};

// Call synchronously from the existing host resolver. A witness identifies
// the struck object. It never grants a bite, a rating or a new endpoint.
inline bool Inspect(APawn& Pawn,AIsland& Land,const FHitResult& First,FWitness& Out,
                    FReadback* Trace=nullptr)
{
    Out={};
    if (Trace) *Trace={};
    if (!IsInGameThread() || !IsValid(&Pawn) || !IsValid(&Land) || !Pawn.HasAuthority() ||
        !Pawn.IsPlayerControlled() || !Pawn.IsLocallyControlled() || Pawn.GetNetMode()!=NM_Standalone ||
        !IsValid(Pawn.GetWorld()) || Pawn.GetWorld()!=Land.GetWorld() || !Land.HasAuthority() ||
        !Land.IsWildwood() || Land.IsShowcase() || !Land.Ready || !Land.WorldId.IsValid() ||
        !Land.Digest || Land.AuthoredRevision!=1 || Land.Recipe.ForestVersion!=2) return false;
    if (Trace) Trace->Stage=TEXT("first");
    if (!First.IsValidBlockingHit() || First.Item<0 || First.GetActor()!=&Land ||
        First.ImpactPoint.ContainsNaN() || First.ImpactNormal.ContainsNaN() ||
        !First.ImpactNormal.IsNormalized() || First.TraceStart.ContainsNaN() ||
        First.TraceEnd.ContainsNaN()) return false;
    if (Trace) Trace->Stage=TEXT("instance");
    auto* Group=Cast<UInstancedStaticMeshComponent>(First.GetComponent());
    if (!IsValid(Group) || Group->GetOwner()!=&Land || !Group->IsRegistered() ||
        !Group->IsQueryCollisionEnabled() || Group->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        Group->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
        First.Item>=Group->GetInstanceCount()) return false;
    if (Trace) Trace->Stage=TEXT("mesh");
    const bool Tree=Group==Land.WildwoodCarrier();
    UStaticMesh* Mesh=Group->GetStaticMesh();
    if (!IsValid(Mesh) || (Tree ? Mesh!=Land.Spruce.Get() : Mesh!=Land.Boulder.Get())) return false;
    if (!Tree)
    {
        // SM_BoulderFit inherits a single convex simple-as-complex body.
        // A face number on that hull cannot identify a concave shoulder.
        if (Trace) Trace->Stage=TEXT("stone-setup");
        const auto* Setup=Mesh->GetBodySetup();
        if (!Setup) return false;
        if (Trace) Trace->Stage=TEXT("convex-stone");
        if (Setup->GetCollisionTraceFlag()==CTF_UseSimpleAsComplex &&
            Setup->AggGeom.GetElementCount()==1) return false;
        if (Trace) Trace->Stage=TEXT("no-stone-face");
        if (First.FaceIndex<0) return false;
    }
    FWitness W;
    W.Group=Group;
    W.Mesh=Mesh;
    W.World=Land.WorldId;
    W.Digest=Land.Digest;
    W.Revision=Land.AuthoredRevision;
    W.Item=First.Item;
    W.Face=First.FaceIndex;
    W.Impact=First.ImpactPoint;
    W.Normal=First.ImpactNormal;
    W.Incoming=(FVector(First.TraceEnd)-FVector(First.TraceStart)).GetSafeNormal();
    if (Trace) Trace->Stage=TEXT("approach");
    if ((W.Normal|W.Incoming)>-.10 || !Group->GetInstanceTransform(W.Item,W.Pose,true) ||
        W.Pose.ContainsNaN() || W.Pose.GetScale3D().GetMin()<=0.) return false;
    if (Trace) Trace->Stage=TEXT("body");
    const auto* Body=Group->GetBodyInstance(NAME_None,false,W.Item);
    if (!Body || !Body->IsValidBodyInstance() || Body->IsInstanceSimulatingPhysics() ||
        !Body->Scale3D.Equals(W.Pose.GetScale3D(),.00001)) return false;
    if (Trace) Trace->Stage=TEXT("transform");
    const FTransform Actual=Body->GetUnrealWorldTransform();
    if (!Actual.GetLocation().Equals(W.Pose.GetLocation(),.1) ||
        !Actual.GetRotation().Equals(W.Pose.GetRotation(),.00001)) return false;
    W.Local=W.Pose.InverseTransformPosition(W.Impact);
    if (W.Local.ContainsNaN()) return false;
    if (Tree)
    {
        namespace Art=Verdant::Arbor::Stand;
        if (Trace) Trace->Stage=TEXT("population");
        const auto* Forest=Land.ReadyCanopy();
        const auto* Terrain=Land.ReadyValley();
        const auto* Setup=Mesh->GetBodySetup();
        if (!Forest || !Terrain || !Setup || Setup->AggGeom.GetElementCount()!=1 ||
            Setup->AggGeom.SphylElems.Num()!=1 || !Land.GetActorScale3D().Equals(FVector::OneVector,.00001))
            return false;
        if (Trace) Trace->Stage=TEXT("stem");
        const auto Local=W.Pose.GetRelativeTransform(Land.GetActorTransform());
        const auto Row=StemAt(*Forest,Terrain->Field.Seed,Verdant::Wildwood::Limit,ToPoint(Local.GetLocation()));
        if (!Row) return false;
        if (Trace) {Trace->Stage=TEXT("form"); Trace->Form=Row->Form;}
        const auto* Form=Art::Find(Row->Form);
        if (!Form || Form->Intent!=Art::Collision::ExistingProxy ||
            !Local.GetScale3D().Equals(FVector(Row->Scale),.00001) ||
            !Local.GetRotation().Equals(FRotator(0.,Row->Yaw,0.).Quaternion(),.00001)) return false;
        const auto& Shape=Setup->AggGeom.SphylElems[0];
        if (Trace) Trace->Stage=TEXT("capsule");
        if (!Shape.Center.Equals(FVector(4.,-2.,199.),.1) ||
            !Shape.Rotation.RotateVector(FVector::UpVector).Equals(FVector::UpVector,.00001) ||
            FMath::Abs(Shape.Radius-100.*Form->TrunkRadiusM)>.1 ||
            FMath::Abs(Shape.Length+2.*Shape.Radius-100.*Form->TrunkHeightM)>.1) return false;
        if (Trace)
        {
            Trace->Stage=TEXT("bark");
            Trace->Height=W.Local.Z;
            Trace->RadiusError=FMath::Abs((W.Local-Shape.Center).Size2D()-Shape.Radius);
        }
        if (!OnStem(ToPoint(W.Local-Shape.Center),ToPoint(W.Pose.InverseTransformVectorNoScale(W.Normal)),
                    Shape.Radius,.5*Shape.Length,W.Local.Z)) return false;
        W.Population=Forest->Snapshot();
        W.RadiusCm=Shape.Radius*W.Pose.GetScale3D().X;
        W.HalfShaftCm=.5*Shape.Length*W.Pose.GetScale3D().Z;
        W.CentreHeightCm=Shape.Center.Z*W.Pose.GetScale3D().Z;
        W.Stem=Row->Id;
        W.Form=Row->Form;
        W.Kind=ESurface::Stem;
    }
    else W.Kind=ESurface::Stone;

    // Independent physical-channel sweep on the ORIGINAL short segment.
    // Never search behind a leaf or a different, nearer body for a catch.
    if (Trace) Trace->Stage=TEXT("pawn-sweep");
    FHitResult Physical;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(TetherNatural),false,&Pawn);
    Q.bFindInitialOverlaps=true;
    if (!Pawn.GetWorld()->SweepSingleByChannel(Physical,First.TraceStart,First.TraceEnd,
        FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(float(FShot::RadiusCm)),Q) ||
        !Physical.IsValidBlockingHit()) return false;
    if (Trace)
    {
        Trace->Stage=TEXT("pawn-body");
        Trace->PhysicalItem=Physical.Item;
        Trace->ImpactGap=FVector::Distance(W.Impact,Physical.ImpactPoint);
    }
    if (Physical.GetComponent()!=Group || Physical.Item!=First.Item) return false;
    if (Trace) Trace->Stage=TEXT("pawn-skin");
    if (!W.Impact.Equals(Physical.ImpactPoint,1.) || (W.Normal|Physical.ImpactNormal)<.95) return false;
    if (Trace) Trace->Stage=TEXT("witness");
    Out=W;
    return true;
}

// Original is retained by the host for this shot. Current is read anew.
// Only the host can bind a signed structural feature to the exact witness.
inline bool Resolve(const FWitness& Original,const FWitness& Current,const Grant& Approval,FSupport& Out)
{
    Out={};
    if (!IsInGameThread() || !Original.Same(Current) || !Valid(Approval) ||
        Approval.Pin.WorldCm!=ToPoint(Current.Impact) || Approval.Pin.LocalCm!=ToPoint(Current.Local) ||
        (Current.Kind==ESurface::Stem && Approval.Feature!=Current.Stem)) return false;
    const auto& Pin=Approval.Pin;
    Out={Pin.Body,Pin.Component,Pin.Generation,Current.Local,Current.Impact,Approval.ContinuousN};
    return true;
}
}

#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "NurseLogUE.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

namespace Verdant::Relics::NurseLog
{
// UE 5.9 LineTraceComponent uses BuildOverlapAll for the geometry hit.
// Buried wood can intercept a scene ray. Trace only the installed bed and
// independently require that it blocks both physical and sight queries.
inline bool GroundContact(UPrimitiveComponent& Surface,const FVector& A,const FVector& B,FHitResult& H)
{
    if (!Surface.IsRegistered() || !Surface.IsQueryCollisionEnabled() || !Surface.IsPhysicsStateCreated() ||
        Surface.GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        Surface.GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block) return false;
    FCollisionQueryParams Query;
    Query.bTraceComplex=true;
    return Surface.LineTraceComponent(H,A,B,Query) && H.GetComponent()==&Surface &&
        !H.bStartPenetrating && H.Time>0.f && H.Time<1.f && H.ImpactNormal.Z>0. &&
        H.ImpactPoint.Equals(FMath::Lerp(A,B,double(H.Time)),.01);
}

struct FTarget
{
    Bodies::Carrier* Component;
    int32 Instance;
    Frame Pose;
    bool Hit(const FHitResult& H) const
    {
        return H.bBlockingHit && !H.bStartPenetrating && H.GetComponent()==Component && H.Item==Instance;
    }
};
inline std::optional<FTarget> Locate(const Bodies::FHost& Host,uint64 Id,unsigned Code)
{
    if (Host.Receipt!=Wood || !Host.Current(Host.Generation)) return {};
    for (const auto& G:Host.Groups)
        for (int32 I=0;I<int32(G.Items.size());++I)
            if (G.Items[I].Event==Id && G.Items[I].Form==Code)
                return FTarget{G.Component.Get(),I,G.Items[I].Pose};
    return {};
}
struct FChecks
{
    int32 Floor=0,Keel=0,Pads=0,WoodHits=0;
    double WorstFloorCm=0.,WorstPadCm=0.;
};

// Explicit inspection only, outside timing. Surface is the installed
// collision terrain. Query its own triangles even where the wood above
// blocks visibility. All wood, entrance and bore rays are unfiltered.
inline bool Inspect(const Bodies::FHost& Host,const Scene& Full,UPrimitiveComponent& Surface,FChecks& Out)
{
    Out={};
    const auto Log=Locate(Host,Treefall,Uprooted);
    const auto Maple=Locate(Host,9537249463935028319ull,Hollow);
    auto* Owner=Host.HostIsland.Get();
    const auto& PlateMesh=Full.SoilMesh;
    if (!Owner || !Owner->GetWorld() || !Log || !Maple || Log->Pose!=Full.Site.Pose ||
        Full.Site.Token!=Host.Generation || PlateMesh.Stamp.Token!=Host.Generation ||
        PlateMesh.Stamp.Id!=Treefall || !Surface.IsRegistered() || !Surface.IsQueryCollisionEnabled() ||
        Surface.GetOwner()!=Owner) return false;
    const auto Map=Owner->GetActorTransform();
    if (!Map.GetScale3D().Equals(FVector::OneVector,.0001)) return false;
    const auto WorldPoint=[&](Point P){return Map.TransformPosition(100.*Bodies::Vector(P));};
    const auto Grade=[&](Point P,double LimitCm){
        FHitResult Hit;
        const auto Centre=WorldPoint(P);
        const auto Up=Map.TransformVectorNoScale(FVector(0.,0.,18.));
        if (!GroundContact(Surface,Centre+Up,Centre-Up,Hit)) return false;
        const double Error=FVector::Distance(Hit.ImpactPoint,Centre);
        if (LimitCm>.10) Out.WorstPadCm=FMath::Max(Error,Out.WorstPadCm);
        else Out.WorstFloorCm=FMath::Max(Error,Out.WorstFloorCm);
        if (!(Error<=LimitCm)) return false;
        ++Out.Floor;
        return true;
    };
    // Sample the dimple and raised rim, every triangle interior, every
    // root support, all eleven continuous keel stations and litter pivots.
    for (const auto& V:PlateMesh.Vertices)
        if (!Grade({V.P.X,V.P.Y,V.P.Z},.10)) return false;
    for (const auto& Face:PlateMesh.Faces)
    {
        Point P{};
        for (int I:Face)
        {
            const auto& V=PlateMesh.Vertices[I].P;
            P.X+=V.X/3.; P.Y+=V.Y/3.; P.Z+=V.Z/3.;
        }
        if (!Grade(P,.10)) return false;
    }
    for (const auto& Foot:Art::PlateFeet)
    {
        if (!Grade(Log->Pose.At(Foot.X,Foot.Y),1.81)) return false;
        ++Out.Pads;
    }
    for (const auto& Q:Full.Site.Strip)
    {
        if (!Grade(Q.Floor,.10)) return false;
        ++Out.Keel;
    }
    for (const auto& D:Full.Drift) if (!Grade(D.Pose.Origin,.10)) return false;
    auto* WorldRef=Owner->GetWorld();
    const auto Probe=[&](const FTarget& T,Point A,Point B,float RadiusCm,bool ExpectedHit){
        FHitResult Hit;
        const auto P=WorldPoint(T.Pose.At(A.X,A.Y,A.Z));
        const auto Q=WorldPoint(T.Pose.At(B.X,B.Y,B.Z));
        const bool Block=WorldRef->SweepSingleByChannel(Hit,P,Q,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(RadiusCm));
        if (!ExpectedHit) return !Block && !Hit.bStartPenetrating;
        if (!Block || !T.Hit(Hit)) return false;
        ++Out.WoodHits;
        return true;
    };
    for (double X:{.25,.50,1.,1.50,2.,2.50,3.,3.50,4.,4.50,5.,5.50,5.86})
        if (!Probe(*Log,{X,0.,1.60},{X,0.,.15},2.f,true)) return false;
    const auto M=Art::Find(Uprooted)->Mouth;
    if (!Probe(*Log,{M.X-1.60,M.Y,.19},{M.X+.52,M.Y,.19},15.f,false) ||
        !Probe(*Log,{M.X+.52,M.Y,.19},{M.X+1.28,M.Y,.19},15.f,true) ||
        !Probe(*Maple,{-.36,0.,.23},{.46,0.,.23},10.f,false) ||
        !Probe(*Maple,{.46,0.,.23},{.96,0.,.23},8.f,true)) return false;
    return Host.Current(Full.Site.Token);
}

// Observe actual character movement, without setting pawn position,
// injecting controls, changing floor state or overriding shore recovery.
// Record a deliberate transverse step over the middle of the log. A
// teleport, missing sample, changed generation, jump or missed body
// invalidates the attempt. The caller records both directions separately.
struct FWalk
{
    TWeakObjectPtr<ACharacter> Player;
    TWeakObjectPtr<Bodies::Carrier> Carrier;
    int32 Instance=INDEX_NONE;
    uint64 Token=0;
    double Time=0.;
    FVector Last=FVector::ZeroVector;
    int32 Sign=0,Contacts=0;
    bool Finished=false,Failed=false;

    bool Sample(const Bodies::FHost& Host,ACharacter& Pawn,UPrimitiveComponent& Terrain,bool Discontinuity)
    {
        if (Failed || Finished) return false;
        const auto Fail=[&](){Failed=true;return false;};
        const auto Log=Locate(Host,Treefall,Uprooted);
        const auto* Owner=Host.HostIsland.Get();
        const auto* Move=Pawn.GetCharacterMovement();
        const auto* Capsule=Pawn.GetCapsuleComponent();
        if (!Log || !Owner || !Move || !Capsule || !Pawn.IsPlayerControlled() ||
            Owner->GetWorld()!=Pawn.GetWorld() || Terrain.GetOwner()!=Owner ||
            !Move->IsMovingOnGround() || !Move->CurrentFloor.IsWalkableFloor() ||
            Discontinuity) return Fail();
        const auto& Floor=Move->CurrentFloor.HitResult;
        const auto Position=Pawn.GetActorLocation();
        const auto Feet=Position-FVector(0.,0.,Capsule->GetScaledCapsuleHalfHeight());
        const auto Island=Owner->GetActorTransform().InverseTransformPosition(Feet)*.01;
        const auto Q=Bodies::LocalPoint(Log->Pose,{Island.X,Island.Y,Island.Z});
        if (!(Q.X>=2.1 && Q.X<=3.5 && FMath::Abs(Q.Y)<2.4 && FMath::Abs(Q.Z)<.95)) return Fail();
        const auto Now=double(Pawn.GetWorld()->GetTimeSeconds());
        if (!Token)
        {
            if (Floor.GetComponent()!=&Terrain || FMath::Abs(Q.Y)<1.) return Fail();
            Player=&Pawn;
            Carrier=Log->Component;
            Instance=Log->Instance;
            Token=Host.Generation;
            Sign=Q.Y<0. ? -1 : 1;
        }
        else
        {
            const auto Step=Now-Time;
            if (Player.Get()!=&Pawn || Carrier.Get()!=Log->Component || Instance!=Log->Instance ||
                Host.Generation!=Token || !(Step>0. && Step<=.1) ||
                FVector::Dist2D(Last,Position)>30. || FMath::Abs(Last.Z-Position.Z)>Move->MaxStepHeight+5.) return Fail();
        }
        if (Log->Hit(Floor)) ++Contacts;
        else if (Floor.GetComponent()!=&Terrain) return Fail();
        if (Q.Y*Sign<=-1.)
        {
            if (Contacts<2 || Floor.GetComponent()!=&Terrain) return Fail();
            Finished=true;
        }
        Time=Now;
        Last=Position;
        return true;
    }
};
}
#endif

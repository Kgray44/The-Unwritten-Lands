#pragma once

#include "Strand.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace Ingenuity
{
// Game-thread, one instance per stand. The supplied rig-space box covers
// all three lines including radii and travel. Leave the stand's solid case,
// terrain and physical props in the scene. The pawn is swept separately.
struct FSceneContact
{
    void Begin(AActor& Bench,ACharacter& Player,const FTransform& RigToWorld,
        Flex::Point Centre,Flex::Point Extent,double Seconds,bool Sleeping=false,bool ExternalOnly=false)
    {
        Remaining=0;
        ProbeReady=!Sleeping;
        Cleared=false;
        UWorld* World=IsValid(&Bench) ? Bench.GetWorld() : nullptr;
        if (!IsValid(World) || !IsValid(&Player) || Player.GetWorld()!=World ||
            !RigToWorld.IsValid() || RigToWorld.GetMinimumAxisScale()<1.e-5 ||
            !Flex::ContactDetail::FiniteCm(Centre) || !Flex::ContactDetail::FiniteCm(Extent) ||
            Extent.X<=0. || Extent.Y<=0. || Extent.Z<=0. || !FMath::IsFinite(Seconds) || Seconds<0.)
        {
            Scene.Reset();
            Occupied=false;
            return;
        }
        const bool NewContext=Scene.Get()!=World || Stand.Get()!=&Bench || Walker.Get()!=&Player ||
            OtherActorsOnly!=ExternalOnly;
        if (NewContext)
        {
            Scene=World;
            Stand=&Bench;
            Walker=&Player;
            Filter.ClearIgnoredSourceObjects();
            Filter.AddIgnoredActor(&Player);
            // Ground fixtures already supply contact cylinders for the
            // actual metalwork. Their pawn keepouts enclose the crimps.
            OtherActorsOnly=ExternalOnly;
            if (ExternalOnly) Filter.AddIgnoredActor(&Bench);
            Filter.bFindInitialOverlaps=true;
            Filter.bTraceComplex=false;
        }
        Previous=NewContext ? RigToWorld : Rig;
        Rig=RigToWorld;
        const FVector Center=Rig.TransformPosition(Vector(Centre));
        const FVector Half=Rig.GetScale3D().GetAbs()*Vector(Extent);
        const FQuat Facing=Rig.GetRotation();
        UntilProbe-=Seconds;
        // A 12 cm margin permits small changes in the enclosing bounds
        // without bypassing the 8 Hz idle cache. Never reuse after travel.
        if (NewContext || UntilProbe<=1.e-8 || !Facing.Equals(BoxRotation,1.e-7) ||
            (Facing.UnrotateVector(Center-BoxCenter).GetAbs()+Half-BoxHalf).GetMax()>0.)
        {
            BoxCenter=Center;
            BoxRotation=Facing;
            BoxHalf=Half+FVector(12.);
            ProbeReady=true;
            const bool WasOccupied=Occupied;
            Occupied=World->OverlapBlockingTestByChannel(Center,Facing,ECC_Pawn,
                FCollisionShape::MakeBox(BoxHalf),Filter);
            Cleared=WasOccupied && !Occupied;
            UntilProbe=.125;
        }
        // Three sixteen-link spans. One spatial sweep and at most two
        // motion sweeps per link, independent of the solver substep count.
        if (Occupied && ProbeReady) Remaining=3*16*3;
    }
    bool LostSupport() const {return Cleared;}
    bool Nearby() const {return Occupied && ProbeReady && Scene.IsValid();}

    // Return one outward correction at A + (B-A)*Along in rig cm.
    // The caller owns pin weights, residual contact and friction.
    bool Project(Flex::Point PrevA,Flex::Point PrevB,Flex::Point A,Flex::Point B,double Radius,
        double& Along,Flex::Point& Normal,double& Depth)
    {
        UWorld* World=Scene.Get();
        if (!World || Remaining<=0 || !Flex::ContactDetail::FiniteCm(Radius) || Radius<=0. ||
            !Flex::ContactDetail::FiniteCm(PrevA) || !Flex::ContactDetail::FiniteCm(PrevB) ||
            !Flex::ContactDetail::FiniteCm(A) || !Flex::ContactDetail::FiniteCm(B)) return false;
        const FVector U=Rig.TransformPosition(Vector(A)),V=Rig.TransformPosition(Vector(B));
        const FVector OldU=Previous.TransformPosition(Vector(PrevA)),OldV=Previous.TransformPosition(Vector(PrevB));
        const FVector Edge=V-U,OldEdge=OldV-OldU;
        const double R=Radius*Rig.GetMaximumAxisScale();
        const auto Ball=FCollisionShape::MakeSphere(float(R));
        auto CastShape=[&](FHitResult& Hit,FVector Start,FVector End,FQuat Rotation,const FCollisionShape& Shape)
        {
            if (Remaining<=0) return false;
            --Remaining;
            return World->SweepSingleByChannel(Hit,Start,End,Rotation,ECC_Pawn,Shape,Filter) &&
                Hit.bBlockingHit && !Hit.Normal.ContainsNaN() && !Hit.Normal.IsNearlyZero();
        };
        auto Contact=[&](double T,FVector Outward,double Push)
        {
            if (!FMath::IsFinite(Push) || !FMath::IsFinite(T) || Push<=.0001) return false;
            // Pull the world-space contact plane back into rig space.
            const FVector Local=Rig.InverseTransformVectorNoScale(Outward)*Rig.GetScale3D();
            const double Scale=Local.Size();
            if (!(Scale>1.e-8)) return false;
            Along=T;
            Normal={Local.X/Scale,Local.Y/Scale,Local.Z/Scale};
            Depth=(Push+.01)/Scale;
            return true;
        };

        // Resolve the original side of a thin wall before testing the
        // final pose. A translating capsule covers the link interior,
        // including obstacles too small to touch either endpoint.
        const FVector DA=U-OldU,DB=V-OldV,Motion=(DA+DB)*.5;
        const double Threshold=.25*R*R;
        if (Motion.SizeSquared()>Threshold && OldEdge.SizeSquared()>1.e-8)
        {
            const FVector Origin=(OldU+OldV)*.5;
            const auto Axis=FQuat::FindBetweenNormals(FVector::UpVector,OldEdge.GetSafeNormal());
            const auto Tube=FCollisionShape::MakeCapsule(float(R),float(R+.5*OldEdge.Size()));
            FHitResult Hit;
            if (CastShape(Hit,Origin,Origin+Motion,Axis,Tube) && !Hit.bStartPenetrating)
            {
                const FVector N=Hit.Normal.GetSafeNormal();
                const FVector Offset=Hit.ImpactPoint+N*R-Hit.Location;
                const double T=std::clamp(.5+(Offset|OldEdge)/OldEdge.SizeSquared(),0.,1.);
                const FVector Drift=(DA+(DB-DA)*T-Motion)*double(Hit.Time);
                // A rotating link only approximately follows the capsule.
                // Reject a stale witness and try the faster tip below.
                if (Drift.SizeSquared()<=Threshold &&
                    Contact(T,N,R+((Hit.ImpactPoint-U-Edge*T)|N))) return true;
            }
        }
        if ((DA-DB).SizeSquared()>Threshold || OldEdge.SizeSquared()<=1.e-8)
        {
            const bool First=DA.SizeSquared()>=DB.SizeSquared();
            const FVector Start=First ? OldU : OldV,End=First ? U : V;
            FHitResult Hit;
            if ((End-Start).SizeSquared()>Threshold &&
                CastShape(Hit,Start,End,FQuat::Identity,Ball) && !Hit.bStartPenetrating)
            {
                const FVector N=Hit.Normal.GetSafeNormal();
                if (Contact(First ? 0. : 1.,N,(Hit.Location-End)|N)) return true;
            }
        }

        // Current swept sphere includes stationary or already overlapping
        // links. Initial overlaps have no meaningful impact point. Use
        // Chaos's minimum translation distance along the shape normal.
        FHitResult Hit;
        if (!CastShape(Hit,U,V,FQuat::Identity,Ball)) return false;
        const FVector N=Hit.Normal.GetSafeNormal();
        if (Hit.bStartPenetrating) return Contact(0.,N,double(Hit.PenetrationDepth));
        const double T=std::clamp(((Hit.ImpactPoint-U)|Edge)/std::max(1.e-12,Edge.SizeSquared()),0.,1.);
        return Contact(T,N,(Hit.Location-U-Edge*T)|N);
    }

private:
    static FVector Vector(Flex::Point P) {return FVector(P.X,P.Y,P.Z);}
    TWeakObjectPtr<UWorld> Scene;
    TWeakObjectPtr<AActor> Stand;
    TWeakObjectPtr<ACharacter> Walker;
    FCollisionQueryParams Filter;
    FTransform Rig=FTransform::Identity,Previous=FTransform::Identity;
    FQuat BoxRotation=FQuat::Identity;
    FVector BoxCenter=FVector::ZeroVector,BoxHalf=FVector::ZeroVector;
    double UntilProbe=0.;
    int32 Remaining=0;
    bool Occupied=false,ProbeReady=false,Cleared=false,OtherActorsOnly=false;
};
}

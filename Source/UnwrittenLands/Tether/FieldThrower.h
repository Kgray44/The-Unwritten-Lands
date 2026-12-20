#pragma once

#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "../Engineering/Millwright.h"
#include "../Engineering/ReelAssembly.h"
#include "../Engineering/SharedLineMesh.h"
#include "Action.h"
#include "HeadGeometry.h"
#include "ThrowerFit.h"
#include "ReelWorks.h"

namespace Tether
{
// Centimetres in the fairlead frame. The axle is transverse. Each rigid
// part has one section, built at equip and moved only by its real pivot.
struct FFieldThrower
{
    using FMesh = UProceduralMeshComponent;
    using FPart = Ingenuity::Millwright::FJoinery;
    static inline const FVector RightGrip{ThrowerFit::RightGrip.X,ThrowerFit::RightGrip.Y,ThrowerFit::RightGrip.Z};
    static inline const FVector LeftGrip{-7.,0.,-4.};
    FVector Pivot{}, Dial{};
    FReelWorks Works;

    Ingenuity::LineV1::FLineMesh Strand;
    TWeakObjectPtr<FMesh> Frame, Lever, Needle, Nose, Claws[HeadGeometry::Count];
    TWeakObjectPtr<UMaterialInterface> Finish;
    Ingenuity::LineV1::Key Drawn{};
    double Open = 0., BrakeAngle = -8.;
    bool Posed = false;

    void Clear()
    {
        Strand.Clear();
        Drawn = {};
        auto Drop=[](TWeakObjectPtr<FMesh>& Piece)
        {
            if (auto* M = Piece.Get()) M->DestroyComponent();
            Piece.Reset();
        };
        for (auto& Claw : Claws) Drop(Claw);
        Works.Clear();
        Drop(Nose); Drop(Needle); Drop(Lever); Drop(Frame);
        Posed=false;
        Finish.Reset();
    }
    bool Valid() const
    {
        for (const auto& Claw : Claws) if (!Claw.IsValid()) return false;
        return Frame.IsValid() && Works.Valid() && Lever.IsValid() && Needle.IsValid() &&
            Nose.IsValid() && Finish.IsValid();
    }

    bool Build(USceneComponent* Root, UMaterialInterface* Material, const Ingenuity::Reel::Report& Parts)
    {
        using namespace Ingenuity::Millwright;
        if (!FReelWorks::FitsView(Parts)) return false;
        const double Side=Parts.WidthM*50.+.83;
        const double Z=-Parts.RadiusM*100.;
        using Ingenuity::Reel::Socket;
        FTransform DriveMount,BrakeMount;
        if (!FReelWorks::Seat(Parts,Ingenuity::Reel::Fixed(Parts,Socket::Drive),DriveMount) ||
            !FReelWorks::Seat(Parts,Ingenuity::Reel::Fixed(Parts,Socket::Brake),BrakeMount)) return false;
        Pivot=BrakeMount.GetLocation();
        Finish = Material;
        const FLinearColor Blue(.052f,.088f,.105f,.33f), Edge(.32f,.39f,.40f,.26f);
        const FLinearColor Patina(.13f,.255f,.212f,.64f);
        FPart Stock, Brake, Pointer, Head, Claw;
        // A flared oiled grip with thin laminations, butt cap and an open
        // trigger guard. The spine splits around the line, leaving a sight.
        Stock.Rail({-25,0,-14},{-21,0,-2},4.6,3.5,Heart);
        for (int I=0; I<7; ++I)
        {
            const double K = I*1.46;
            Stock.Rail({-24.7+K/3.,0,-13.+K},{-24.24+K/3.,0,-11.62+K},
                4.78,3.64,Grain(Oak,I*2.4));
        }
        Stock.Rail({-25.2,0,-14.6},{-24.8,0,-13.4},5.2,4.,Bronze);
        Stock.Rail({-22,0,-8},{-17.7,0,-8},.48,1.1,Blue);
        Stock.Rail({-17.7,0,-8},{-16,0,-4.4},.55,1.1,Blue);
        Stock.Rail({-19.8,0,-4},{-20.1,0,-6.7},.6,1.1,Bronze);
        Stock.Rail({-26,0,-2.8},{-19,0,-2.8},4.7,6.,Blue);
        Stock.Rail({-11,0,-3.2},{-2,0,-3.2},3.,4.,Oak);
        Stock.Rail({-11,0,-4.7},{-3,0,-4.7},.45,4.3,Heart);
        for (double S : {-1.,1.})
        {
            Stock.Rail({-24,S*Side,Z},{-10,S*Side,Z},.44,1.24,Blue);
            Stock.Rail({-10,S*Side,Z},{-1,S*1.7,-1.2},1.35,.5,Gunmetal);
            Stock.Rail({-22,S*Side,Z+.63},{-12,S*Side,Z+.63},.28,.22,Bronze);
            Stock.Rail({-22,S*2.1,-1},{-22,S*1.25,1.8},.82,.53,Bronze);
            Stock.Rail({-6,S*2.,-2.2},{-2,S*1.65,-.65},.5,.45,Edge);
        }
        Stock.Rim({-1.35,0,0},1.15,2.16,2.4,Blue,24);
        Stock.Rim({-.26,0,0},1.04,2.3,.52,Bronze,24);
        Stock.Rim({-2.55,0,0},1.08,2.2,.38,Patina,24);
        Stock.Rail({-2.,0.,2.},{-2.,0.,2.94},.4,.39,Cream);
        // Sleeved drive body and two bushings on the actual input axis.
        const double InputX=DriveMount.GetLocation().X;
        Stock.Rail({InputX,.3-Side,Z},{InputX,Side-.3,Z},3.6,3.9,Enamel);
        Stock.Rail({InputX,-Side-3.8,Z},{InputX,Side+.5,Z},.56,.56,Bronze);
        if (!FReelWorks::Bushings(Stock,Parts)) return false;
        // Rear-facing spring gauge. Full sweep is the working brake
        // limit of this assembly. The red index marks that limit.
        Dial={InputX-2.56,-4.65,Z+2.75};
        Stock.Rail({InputX-1.,-4.65,Z},{InputX-1.74,-4.65,Z+2.52},1.24,1.92,Blue);
        Stock.Rim(Dial+FVector(.61,0,0),.04,2.28,.96,Blue,32);
        Stock.Rim(Dial+FVector(.13,0,0),2.06,2.31,.36,Bronze,32);
        for (int I=0; I<=8; ++I)
        {
            const double Angle=1.2-.3*I;
            const FVector Radial(0.,-FMath::Sin(Angle),FMath::Cos(Angle));
            const FVector Centre=Dial+FVector(.087,0.,0.);
            Stock.Rail(Centre+Radial*(I%2 ? 1.76 : 1.51),Centre+Radial*2.03,
                .06,I==8 ? .28 : .13,I==8 ? Vermilion : Cream);
        }
        Pointer.Rail({0.,0.,-.42},{0.,0.,1.61},.09,.17,Vermilion);
        Pointer.Rim({-.06,0.,0.},.015,.32,.17,Bronze,12);
        Brake.Rail({0,0,0},{-4.8,0,2.},.69,.82,Bronze);
        Brake.Rail({-4.7,0,2.},{-6.1,0,2.1},1.,1.4,Patina);

        // Three swept-back talons share a collar. Close against the shaft
        // in the cradle, fan out from their own hinges on launch.
        const auto Shank=Ingenuity::Reel::Fixed(Parts,Socket::Head);
        Head.Rim({-2.8,0,0},.12,Shank.RadiusCm,5.4,Blue,16);
        Head.Rim({-1.4,0,0},.61,1.34,.95,Bronze,16);
        Head.Rim({-5.1,0,0},.48,1.15,1.1,Edge,16);
        Claw.Rail({0,0,0},{-1.2,0,1.55},.69,.86,Bronze);
        constexpr auto Bend=HeadGeometry::Elbow, EndPoint=HeadGeometry::Toe;
        const FVector Joint(Bend.X,Bend.Y,Bend.Z);
        Claw.Rail({-1.2,0,1.55},Joint,.85,.82,Blue);
        Claw.Rail(Joint,{EndPoint.X,EndPoint.Y,EndPoint.Z},HeadGeometry::Width,HeadGeometry::Depth,Edge);
        Frame = Stock.FinishOn(Root,Material);
        Frame->SetAbsolute(true,true,true);
        if (!Works.Build(Frame.Get(),Material,Parts)) return false;
        Lever = Brake.FinishOn(Frame.Get(),Material);
        Needle = Pointer.FinishOn(Frame.Get(),Material);
        Nose = Head.FinishOn(Root,Material);
        Nose->SetAbsolute(true,true,true);
        for (auto& Talon : Claws) Talon = Claw.FinishOn(Nose.Get(),Material);
        return Valid() && Frame->IsRegistered() && Nose->IsRegistered() && Needle->IsRegistered() &&
            Lever->IsRegistered() && Claws[0]->IsRegistered() && Claws[1]->IsRegistered() && Claws[2]->IsRegistered();
    }

    void PoseParts(const FTransform& Pose, FVector Tip, FVector Axis, EStage Stage,
        double Seconds, double PaidM, double Lid, double Load=0., bool Running=false)
    {
        Frame->SetWorldTransform(Pose);
        Works.Pose(PaidM,Lid);
        const bool Held=Stage==EStage::Seated && !Running;
        const double BrakeTarget=Held ? 16. : -8.;
        BrakeAngle=Posed ? FMath::FInterpConstantTo(BrakeAngle,BrakeTarget,Seconds,240.) : BrakeTarget;
        Posed=true;
        Lever->SetRelativeLocationAndRotation(Pivot,FRotator(BrakeAngle,0.,0.));
        Needle->SetRelativeLocationAndRotation(Dial,FQuat(FVector::ForwardVector,1.2-2.4*Load));

        const bool Docked = Stage==EStage::Ready;
        Nose->SetWorldLocationAndRotation(Docked ? Pose.TransformPosition({5.6,0,0}) : Tip,
            Docked ? Pose.GetRotation() : Axis.ToOrientationQuat());
        const double Goal = Stage==EStage::Flight || Stage==EStage::Seated ? 1. : 0.;
        Open = Docked ? 0. : FMath::FInterpConstantTo(Open,Goal,Seconds,12.);
        for (int I=0; I<HeadGeometry::Count; ++I)
        {
            const FQuat Ring(FVector::ForwardVector,HeadGeometry::Ring(I));
            constexpr auto PivotPoint=HeadGeometry::Hinge;
            Claws[I]->SetRelativeLocationAndRotation(Ring.RotateVector({PivotPoint.X,PivotPoint.Y,PivotPoint.Z}),
                Ring*FRotator(HeadGeometry::Pitch(Open),0.,0.).Quaternion());
        }
    }

    bool Present(const FTransform& Pose, const Ingenuity::LineV1::State& State,
        FVector Tip, FVector Axis, EStage Stage, double Seconds, Ingenuity::LineV1::MeshView View,
        double Load, bool Running)
    {
        if (!Valid()) return false;
        PoseParts(Pose,Tip,Axis,Stage,Seconds,State.Current.PaidM,0.,Load,Running);
        const bool Docked = Stage==EStage::Ready;
        if (Drawn.Line && (Docked || !(Drawn==State.Current.Tag.Identity)))
        {
            Strand.Clear();
            Drawn = {};
        }
        if (Docked) return true;
        if (!Drawn.Line)
        {
            if (!Strand.Build(Frame.Get(),Finish.Get(),Works.Diameter*.5,Works.Tint).Ok) return false;
            Drawn = State.Current.Tag.Identity;
        }
        return Strand.Present(State,Seconds,{},View).Ok;
    }
};
}

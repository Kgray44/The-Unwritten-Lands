#pragma once

#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Actor.h"
#include "../Engineering/Millwright.h"
#include "../Engineering/ReelAssembly.h"
#include "../Engineering/SharedLineMesh.h"
#include "Action.h"

namespace Tether
{
// Centimetres in the fairlead frame. The axle is transverse. Each rigid
// part has one section, built at equip and moved only by its real pivot.
struct FFieldThrower
{
    using FMesh = UProceduralMeshComponent;
    using FPart = Ingenuity::Millwright::FJoinery;
    static inline const FVector RightGrip{-23.,0.,-8.}, LeftGrip{-7.,0.,-4.};
    static inline const FVector Pivot{-19.,-4.,-1.};
    FVector Axle{};
    double DrumRadius = 0., CordRadius = 0.;
    FLinearColor CordTint{};

    Ingenuity::LineV1::FLineMesh Strand;
    TWeakObjectPtr<FMesh> Frame, Drum, Lever, Nose, Claws[3];
    TWeakObjectPtr<UMaterialInterface> Finish;
    Ingenuity::LineV1::Key Drawn{};
    double Open = 0.;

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
        Drop(Nose); Drop(Lever); Drop(Drum); Drop(Frame);
        Finish.Reset();
    }
    bool Valid() const
    {
        for (const auto& Claw : Claws) if (!Claw.IsValid()) return false;
        return Frame.IsValid() && Drum.IsValid() && Lever.IsValid() && Nose.IsValid() && Finish.IsValid();
    }

    bool Build(USceneComponent* Root, UMaterialInterface* Material, const Ingenuity::Reel::Report& Parts)
    {
        using namespace Ingenuity::Millwright;
        DrumRadius = Parts.RadiusM*100.;
        CordRadius = Parts.DiameterM*50.;
        Axle = {-15.,0.,-DrumRadius};
        CordTint = Parts.Line.Definition==23 ? FLinearColor(.15f,.29f,.32f,.54f) :
            Parts.Line.Definition==21 ? Cream : FLinearColor(.73f,.56f,.32f,.78f);
        Finish = Material;
        const FLinearColor Blue(.052f,.088f,.105f,.33f), Edge(.32f,.39f,.40f,.26f);
        const FLinearColor Patina(.13f,.255f,.212f,.64f);
        FPart Stock, Spool, Brake, Head, Claw;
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
            Stock.Rail({-24,S*2.9,-2.8},{-12,S*3.65,-2.8},2.6,.65,Blue);
            Stock.Rail({-12,S*3.65,-2.8},{-1,S*1.7,-1.2},1.65,.65,Gunmetal);
            Stock.Rail({-22,S*3.35,-2.4},{-13,S*4.,-2.4},.28,.22,Bronze);
            Stock.Rail({-22,S*2.1,-1},{-22,S*1.25,1.8},.82,.53,Bronze);
            Stock.Rail({-6,S*2.,-2.2},{-2,S*1.65,-.65},.5,.45,Edge);
        }
        Stock.Rim({-1.35,0,0},1.15,2.16,2.4,Blue,24);
        Stock.Rim({-.26,0,0},1.04,2.3,.52,Bronze,24);
        Stock.Rim({-2.55,0,0},1.08,2.2,.38,Patina,24);
        Stock.Rail({-2.,0.,2.},{-2.,0.,2.94},.4,.39,Cream);
        Stock.Rail({-15.,0.,0.},{-2.,0.,0.},2.*CordRadius,2.*CordRadius,CordTint);

        // Build rings about local X, then turn the entire drum onto Y.
        for (int I=0; I<11; ++I)
        {
            const double X = (I-5)*.46;
            Spool.Rim({X,0,0},2.28,DrumRadius,.44,Grain(CordTint,I),20);
        }
        for (double S : {-1.,1.})
        {
            Spool.Rim({S*2.86,0,0},.72,3.36,.54,Blue,24);
            Spool.Rim({S*3.11,0,0},2.98,3.45,.26,Bronze,24);
            Spool.Rim({S*4.1,0,0},.15,1.08,.62,Bronze,16);
            for (int I=0; I<6; ++I)
            {
                const FVector R = FRotator(0.,0.,I*60.).RotateVector(FVector::UpVector);
                const FVector C(S*3.18,0.,0.);
                Spool.Rail(C+R*.76,C+R*3.03,.22,.46,I ? Edge : Vermilion);
            }
        }
        Spool.Rim({},.06,.79,9.,Gunmetal,16);
        Brake.Rail({0,0,0},{-4.8,0,2.},.69,.82,Bronze);
        Brake.Rail({-4.7,0,2.},{-6.1,0,2.1},1.,1.4,Patina);

        // Three swept-back talons share a collar. Close against the shaft
        // in the cradle, fan out from their own hinges on launch.
        Head.Rim({-2.8,0,0},.12,.86,5.4,Blue,16);
        Head.Rim({-1.4,0,0},.61,1.34,.95,Bronze,16);
        Head.Rim({-5.1,0,0},.48,1.15,1.1,Edge,16);
        Claw.Rail({0,0,0},{-1.2,0,1.55},.69,.86,Bronze);
        Claw.Rail({-1.2,0,1.55},{-4.6,0,2.36},.85,.82,Blue);
        Claw.Rail({-4.6,0,2.36},{-6.3,0,.92},.6,.55,Edge);
        Frame = Stock.FinishOn(Root,Material);
        Frame->SetAbsolute(true,true,true);
        Drum = Spool.FinishOn(Frame.Get(),Material);
        Lever = Brake.FinishOn(Frame.Get(),Material);
        Nose = Head.FinishOn(Root,Material);
        Nose->SetAbsolute(true,true,true);
        for (auto& Talon : Claws) Talon = Claw.FinishOn(Nose.Get(),Material);
        return Valid() && Frame->IsRegistered() && Nose->IsRegistered() && Drum->IsRegistered() &&
            Lever->IsRegistered() && Claws[0]->IsRegistered() && Claws[1]->IsRegistered() && Claws[2]->IsRegistered();
    }

    bool Present(const FTransform& Pose, const Ingenuity::LineV1::State& State,
        FVector Tip, FVector Axis, EStage Stage, double Seconds)
    {
        if (!Valid()) return false;
        Frame->SetWorldTransform(Pose);
        const double Roll = State.Current.PaidM*100./DrumRadius;
        Drum->SetRelativeLocationAndRotation(Axle,FQuat(FVector::UpVector,UE_DOUBLE_HALF_PI)*
            FQuat(FVector::ForwardVector,Roll));
        Lever->SetRelativeLocationAndRotation(Pivot,FRotator(Stage==EStage::Seated ? 16. : -8.,0.,0.));

        const bool Docked = Stage==EStage::Ready;
        Nose->SetWorldLocationAndRotation(Docked ? Pose.TransformPosition({5.6,0,0}) : Tip,
            Docked ? Pose.GetRotation() : Axis.ToOrientationQuat());
        const double Goal = Stage==EStage::Flight || Stage==EStage::Seated ? 1. : 0.;
        Open = Docked ? 0. : FMath::FInterpConstantTo(Open,Goal,Seconds,12.);
        for (int I=0; I<3; ++I)
        {
            const FQuat Ring(FVector::ForwardVector,I*2.*UE_DOUBLE_PI/3.);
            Claws[I]->SetRelativeLocationAndRotation(Ring.RotateVector({-1.4,0.,1.1}),
                Ring*FRotator(8.-40.*Open,0.,0.).Quaternion());
        }
        if (Drawn.Line && (Docked || !(Drawn==State.Current.Tag.Identity)))
        {
            Strand.Clear();
            Drawn = {};
        }
        if (Docked) return true;
        if (!Drawn.Line)
        {
            if (!Strand.Build(Frame.Get(),Finish.Get(),CordRadius,CordTint).Ok) return false;
            Drawn = State.Current.Tag.Identity;
        }
        return Strand.Present(State,Seconds).Ok;
    }
};
}

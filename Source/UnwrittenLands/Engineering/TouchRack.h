#pragma once
#include "LooseLine.h"
#include "Millwright.h"
#include "PendantArt.h"
#include "SceneContact.h"
#include "Components/CapsuleComponent.h"

namespace Ingenuity
{
// The mount supplies the upper timber and the character walking past it.
// No collision body or movement code is added to the character.
struct FTouchRack
{
    Flex::HangingSet Lines;
    FSceneContact Scene;
    FPendantArt Art[Flex::HangingSet::Lines];
    TWeakObjectPtr<USceneComponent> Rail;
    TWeakObjectPtr<ACharacter> Walker;
    bool Shown=false;
    double LastProbe=-1.;
    static FVector Vector(Flex::Point P) {return {P.X,P.Y,P.Z};}
    static Flex::Point Local(FVector P) {return {P.X,P.Y,P.Z};}

    bool Build(AActor& Bench,ACharacter& Player)
    {
        if (Rail.IsValid() || !IsValid(&Bench) || !IsValid(&Player) ||
            !IsValid(Bench.GetRootComponent()) || !IsValid(Player.GetCapsuleComponent()) ||
            !IsValid(Bench.GetWorld()) || Player.GetWorld()!=Bench.GetWorld()) return false;
        auto* Finish=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!IsValid(Finish)) return false;
        namespace M=Millwright;
        M::FJoinery Frame;
        // Paired cantilevers fixed to the existing oak crosspiece.
        for (double Y : {24.,50.})
        {
            Frame.Rail({14.,Y,252.},{14.,Y,278.},11.,10.,M::Heart);
            Frame.Rail({22.,Y,272.},{-208.,Y,272.},9.,10.,M::Oak);
            Frame.Rail({14.,Y,233.},{-72.,Y,268.},5.,6.,M::Heart);
            Frame.Rail({14.,Y,233.},{14.,Y,253.},6.,6.,M::Gunmetal);
            for (double X : {-69.,-188.,8.})
                Frame.Rail({X,Y,266.},{X,Y,278.},4.,12.,M::Bronze);
        }
        Frame.Rail({Lines.X,-8.,267.},{Lines.X,59.,267.},9.,7.,M::Gunmetal);
        for (int I=0;I<Flex::HangingSet::Lines;++I)
        {
            const auto A=Vector(Lines.Pin(I));
            Frame.Rim(A+FVector(0.,0.,2.),.65,3.,5.,M::Bronze,16);
            Frame.Rim(A+FVector(0.,0.,2.),.25,1.2,6.,M::Gunmetal,12);
        }
        auto* Hub=Frame.FinishOn(Bench.GetRootComponent(),Finish);
        if (!IsValid(Hub)) return false;
        // Keep a failed registration from leaving part of the rack behind.
        bool Ready=Hub->IsRegistered();
        for (int I=0;Ready && I<Flex::HangingSet::Lines;++I)
            Ready=Art[I].Build(Hub,Finish,I,Lines.Line[I].Pitch,Lines.Line[I].Nodes);
        if (!Ready)
        {
            for (auto& LineArt:Art) LineArt.Clear();
            Hub->DestroyComponent();
            return false;
        }
        Rail=Hub;
        Walker=&Player;
        Shown=true;
        return true;
    }
    void Show(bool Value)
    {
        if (Shown==Value || !Rail.IsValid()) return;
        Shown=Value;
        if (auto* Hub=Rail.Get()) Hub->SetVisibility(Value,true);
        if (!Value)
        {
            Lines=Flex::HangingSet{};
            LastProbe=-1.;
            Scene=FSceneContact{};
        }
        else for (int I=0;I<Flex::HangingSet::Lines;++I) Art[I].Present(Lines.Line[I].Nodes);
    }
    bool Awake() const {return Shown && Rail.IsValid() && Walker.IsValid() && !Lines.Sleeping;}

    Flex::WalkerShape BodyAt(const FTransform& Frame) const
    {
        auto* Capsule=Walker.IsValid() ? Walker->GetCapsuleComponent() : nullptr;
        if (!IsValid(Capsule) || !Capsule->IsRegistered() || !Capsule->IsQueryCollisionEnabled()) return {};
        const auto Centre=Frame.InverseTransformPosition(Capsule->GetComponentLocation());
        const double R=Capsule->GetScaledCapsuleRadius();
        const double H=Capsule->GetScaledCapsuleHalfHeight();
        const auto Axis=Frame.InverseTransformVectorNoScale(Capsule->GetUpVector())*FMath::Max(0.,H-R);
        return {Local(Centre-Axis),Local(Centre+Axis),R};
    }
    bool WakeForStep(const FTransform& Frame)
    {
        const auto Body=BodyAt(Frame);
        if (Lines.MayTouch(Body) || (Lines.Prior.Radius && !Body.Radius)) return true;
        if (Body.Valid()) Lines.Prior=Body;
        return false;
    }
    void Update(AActor& Bench,double Seconds,Flex::Point Air)
    {
        if (!Shown || !Rail.IsValid() || !Walker.IsValid() || !IsValid(&Bench) ||
            !IsValid(Bench.GetWorld()) || !FMath::IsFinite(Seconds) || Seconds<=0.) return;
        const auto Frame=Bench.GetActorTransform();
        const auto Body=BodyAt(Frame);

        // Query the occupied region, padded for the next bounded step.
        // An empty area normally costs one overlap every 125 ms.
        auto Lo=Lines.Pin(0),Hi=Lo;
        for (const auto& Cable:Lines.Line) for (const auto& P:Cable.Nodes)
        {
            Lo=Flex::ContactDetail::Lower(Lo,P);
            Hi=Flex::ContactDetail::Upper(Hi,P);
        }
        const double Margin=8.+550.*FMath::Min(.125,Seconds);
        const double Now=Bench.GetWorld()->GetTimeSeconds();
        const double Elapsed=LastProbe>=0. && LastProbe<=Now ? Now-LastProbe : Seconds;
        LastProbe=Now;
        const bool Idle=Lines.Still(Body,Air);
        Scene.Begin(Bench,*Walker.Get(),Frame,(Lo+Hi)*.5,(Hi-Lo)*.5+Flex::Point{Margin,Margin,Margin},Elapsed,Idle);
        if (Scene.LostSupport() && Lines.Sleeping) Lines.Wake();
        const bool Changed=Lines.Advance(Seconds,Body,Air,Scene);
        if (Changed) for (int I=0;I<Flex::HangingSet::Lines;++I) Art[I].Present(Lines.Line[I].Nodes);
    }
};
}

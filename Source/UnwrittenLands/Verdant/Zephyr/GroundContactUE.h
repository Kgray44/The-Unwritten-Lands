#pragma once
#include "GroundContact.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
namespace Verdant::Zephyr
{
// A transient movable mesh borrows the exact artwork and material from one
// nonblocking floor instance. The source is hidden until the motion settles.
struct FGroundContact
{
    struct Entry
    {
        TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Group;
        TWeakObjectPtr<UStaticMeshComponent> Proxy;
        int32 Index=INDEX_NONE;
        FTransform Start,End;
        GroundContact::Motion Motion;
        double Age{};
    };
    TArray<Entry> Active;
    unsigned Serial{};
    void Finish(Entry& E,bool Settle)
    {
        if (auto* G=E.Group.Get())
            G->UpdateInstanceTransform(E.Index,Settle ? E.End : E.Start,true,true,true);
        if (auto* P=E.Proxy.Get()) P->DestroyComponent();
    }
    void Release()
    {
        for (auto& E:Active) Finish(E,false);
        Active.Reset();
    }
    void Tick(double Dt)
    {
        for (int I=Active.Num()-1;I>=0;--I)
        {
            auto& E=Active[I];
            auto* P=E.Proxy.Get();
            if (!P || !E.Group.IsValid() || Dt>.25)
            {
                Finish(E,false); Active.RemoveAtSwap(I); continue;
            }
            E.Age+=Dt;
            const double T=FMath::Min(1.,E.Age/E.Motion.Duration);
            auto Position=FMath::Lerp(E.Start.GetLocation(),E.End.GetLocation(),GroundContact::Ease(T));
            Position.Z+=E.Motion.Height*GroundContact::Arc(T);
            const auto Q=FQuat::Slerp(E.Start.GetRotation(),E.End.GetRotation(),GroundContact::Ease(T))*
                FQuat(FVector::RightVector,.7*GroundContact::Arc(T)*E.Motion.Turn);
            P->SetWorldLocationAndRotation(Position,Q);
            if (T>=1.)
            {
                Finish(E,true); Active.RemoveAtSwap(I);
            }
        }
    }
    unsigned Plant(AIsland& Island,const FVector& Point,const FVector& Heading,double Speed,double Landing,
                    double Wet,double Rain,double Depth,double Time)
    {
        if (Active.Num()>=GroundContact::MaxMoving || Depth>0. || (Speed<65. && Landing<140.) || Island.GetNetMode()!=NM_Standalone) return 0;
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(&Island);
        struct Choice {UHierarchicalInstancedStaticMeshComponent* G; int32 Index; unsigned Code; FTransform Pose; double D2;};
        TArray<Choice,TInlineAllocator<2>> Best;
        for (auto* G:Groups)
        {
            if (!G || !G->IsRegistered() || !G->IsVisible() || !G->ComponentHasTag(TEXT("GroundContactLitter")) || !G->GetStaticMesh()) continue;
            unsigned Code=0;
            for (const FName Tag:G->ComponentTags)
            {
                const FString Name=Tag.ToString();
                if (Name.StartsWith(TEXT("GroundContactCode"))) Code=FCString::Atoi(*Name.RightChop(17));
            }
            if (Code<401 || Code>410) continue;
            const auto Indices=G->GetInstancesOverlappingSphere(Point,27.,true);
            for (const int32 Index:Indices)
            {
                if (Active.ContainsByPredicate([&](const Entry& E){return E.Group.Get()==G && E.Index==Index;})) continue;
                FTransform T;
                if (!G->GetInstanceTransform(Index,T,true) || T.GetScale3D().IsNearlyZero()) continue;
                const FVector D=T.GetLocation()-Point;
                if (FMath::Abs(D.Z)>13. || D.SizeSquared2D()>27.*27.) continue;
                const double D2=D.SizeSquared();
                if (Best.Num()<GroundContact::MaxPerPlant) Best.Add({G,Index,Code,T,D2});
                else if (D2>Best.Last().D2) continue;
                else Best.Last()={G,Index,Code,T,D2};
                Best.Sort([](const Choice& A,const Choice& B){return A.D2<B.D2;});
            }
        }
        unsigned Snaps=0;
        for (const auto& C:Best)
        {
            if (Active.Num()>=GroundContact::MaxMoving) break;
            const unsigned Key=Coast::Scramble(Island.Digest^unsigned(C.Index)^C.Code^(++Serial*0x91e10da5u));
            const auto Motion=GroundContact::Plan(C.Code,Speed,Landing,Wet,Rain,Depth,double(Key>>8)/16777216.);
            if (!(Motion.Duration>0.)) continue;
            auto Direction=(C.Pose.GetLocation()-Point).GetSafeNormal2D()+Heading*.55;
            if (Direction.IsNearlyZero()) Direction=FVector::ForwardVector;
            const FVector Target=C.Pose.GetLocation()+Direction.GetSafeNormal2D()*Motion.Distance;
            double Floor=0.; FVector Normal; FCoastalWater Water{};
            if (!Island.SampleGround(Target,Floor,Time,&Water,nullptr,&Normal)) continue;
            double OldFloor=0.;
            if (!Island.SampleGround(C.Pose.GetLocation(),OldFloor,Time,nullptr,nullptr,nullptr)) continue;
            const FVector LocalTarget=Island.GetActorTransform().InverseTransformPosition(Target);
            const double WorldFloor=Island.GetActorTransform().TransformPosition(FVector(LocalTarget.X,LocalTarget.Y,Floor)).Z;
            if (Water.Valid && Water.SurfaceZ>WorldFloor) continue;
            if (FMath::Abs(Floor-OldFloor)>8. || Normal.Z<.65) continue;
            FTransform End=C.Pose;
            End.SetLocation(FVector(Target.X,Target.Y,C.Pose.GetLocation().Z+Floor-OldFloor));
            End.SetRotation(FQuat(Normal,Motion.Turn)*C.Pose.GetRotation());
            auto* Proxy=NewObject<UStaticMeshComponent>(&Island,NAME_None,RF_Transient|RF_DuplicateTransient);
            if (!Proxy) continue;
            Proxy->SetMobility(EComponentMobility::Movable);
            Proxy->SetStaticMesh(C.G->GetStaticMesh());
            for (int M=0;M<C.G->GetNumMaterials();++M) Proxy->SetMaterial(M,C.G->GetMaterial(M));
            Proxy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Proxy->SetCanEverAffectNavigation(false);
            Proxy->SetCastShadow(false);
            Proxy->SetWorldTransform(C.Pose);
            Proxy->RegisterComponent();
            FTransform Hidden=C.Pose; Hidden.SetScale3D(FVector::ZeroVector);
            if (!C.G->UpdateInstanceTransform(C.Index,Hidden,true,true,true)) {Proxy->DestroyComponent(); continue;}
            Active.Add({C.G,Proxy,C.Index,C.Pose,End,Motion,0.});
            Snaps+=unsigned(Motion.Brittle);
        }
        return Snaps;
    }
};
}

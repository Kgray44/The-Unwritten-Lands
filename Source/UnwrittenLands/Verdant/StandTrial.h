#pragma once
#include "Arbor/StandDisplay.h"
#include "Biosphere/PilotUE.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace Verdant
{
// Disposable, standalone v8 worlds only. One owner stages the original
// trunk proxies and keeps their renderer available until all art is ready.
struct FStandTrial
{
    TUniquePtr<Biosphere::Regional::FPilot> Job;
    TSharedPtr<Arbor::Pilot::FDisplay> Display;
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Carriers;

    void Clear()
    {
        Arbor::Pilot::Retire(Display);
        if (auto* C=Carriers.Get()) C->DestroyComponent();
        Carriers.Reset();
        Job.Reset();
    }
    void Weather(const FLinearColor& Wind,float Epoch,float Response,float Wetness)
    {
        if (!Display) return;
        const bool Live=Arbor::Pilot::Refresh(Display,Wind,Epoch,Response,Wetness);
        if (auto* C=Carriers.Get())
        {
            const bool Fallback=!Live || !Arbor::Pilot::Visible(Display);
            if (C->IsVisible()!=Fallback) C->SetVisibility(Fallback);
        }
    }

    bool Register(AIsland& Island,UHierarchicalInstancedStaticMeshComponent& Stock,
                  const Biosphere::Regional::PilotBatch& Batch)
    {
        TMap<uint64,FTransform> Authorized;
        TArray<FTransform> Poses;
        for (const auto& Row:Batch.Trees())
        {
            if (Row.Intent!=Arbor::Stand::Collision::ExistingProxy) continue;
            const auto Art=Arbor::Stand::Asset(Row.Form);
            if (!Art || Art->Fallback.ResolveObject()!=Stock.GetStaticMesh()) return false;
            const auto Tree=Biosphere::Regional::TrunkCandidate(Region(Island),Row,*Art);
            if (!Tree || Authorized.Contains(Row.Id)) return false;
            Poses.Add(Tree->IslandCm);
            Authorized.Add(Row.Id,Tree->IslandCm);
        }
        if (Poses.Num()!=Batch.Physical) return false;
        if (!Poses.IsEmpty())
        {
            auto* C=NewObject<UHierarchicalInstancedStaticMeshComponent>(&Island,NAME_None,RF_Transient);
            Carriers=C;
            C->SetupAttachment(Island.GetRootComponent());
            C->SetMobility(Stock.Mobility);
            C->SetStaticMesh(Stock.GetStaticMesh());
            C->SetMaterial(0,Stock.GetMaterial(0));
            C->SetCanEverAffectNavigation(false);
            C->SetCollisionProfileName(TEXT("BlockAll"));
            C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            C->SetGenerateOverlapEvents(false);
            C->AddInstances(Poses,false,false,false);
            C->RegisterComponent();
            if (!C->IsRegistered() || !C->IsQueryCollisionEnabled() || C->GetInstanceCount()!=Poses.Num())
                return false;
            for (int32 I=0;I<Poses.Num();++I)
            {
                FTransform Actual;
                if (!C->GetInstanceTransform(I,Actual) || !Actual.Equals(Poses[I],.001) ||
                    !C->GetBodyInstance(NAME_None,false,I)) return false;
            }
        }
        Display=Arbor::Pilot::Stage(Island,Batch,Authorized);
        return Display.IsValid();
    }

    template<class Scene>
    bool Advance(Scene& S,bool Cleared,double Start,int32 FirstHerb)
    {
        if (!Job) return false;
        using EStage=Biosphere::Regional::Phase;
        const auto Status=Job->Advance(S,Cleared,Start);
        if (Status!=EStage::Ready && Status!=EStage::Fallback) return true;
        const auto* Batch=Job->Resolve(S,Cleared);
        if (!Batch || !Register(*S.Owner.Get(),*S.Stock.Get(),*Batch))
        {
            UE_LOG(LogTemp,Warning,TEXT("VALLEY_PILOT retained original stand phase=%d ready=%d"),
                int(Status),int(Batch!=nullptr));
            Clear();
            return false;
        }
        for (const auto& Herb:Batch->Plants())
            S.Plants[FirstHerb+int(Herb.Kind)].Add(Biosphere::Pose(Herb));
        UE_LOG(LogTemp,Display,TEXT("VALLEY_PILOT proxies=%d herbs=%d commit_ms=%.3f"),
            Batch->Physical,int(Batch->Plants().size()),(FPlatformTime::Seconds()-Start)*1000.);
        Job.Reset();
        return false;
    }
};
}

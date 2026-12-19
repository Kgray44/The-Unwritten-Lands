#pragma once
#include "Arbor/StandDisplay.h"
#include "Biosphere/PilotUE.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Biosphere/WestStandUE.h"
#include "Biosphere/UplandStandUE.h"
#include "CoveSupports.h"
#endif
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace Verdant
{
// Disposable, standalone v8 worlds only. One owner stages the original
// trunk proxies and keeps their renderer available until all art is ready.
struct FStandLayer
{
    TSharedPtr<Arbor::Pilot::FDisplay> Display;
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Carriers;
    int32 VerifiedBodies=0;

    void Clear()
    {
        Arbor::Pilot::Retire(Display);
        if (auto* C=Carriers.Get()) C->DestroyComponent();
        Carriers.Reset();
        VerifiedBodies=0;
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

    template<class BatchType>
    bool Register(AIsland& Island,UHierarchicalInstancedStaticMeshComponent& Stock,
                  const BatchType& Batch)
    {
        TMap<uint64,FTransform> Authorized;
        TArray<FTransform> Poses;
        for (const auto& Row:Batch.Trees())
        {
            if (Row.Intent!=Arbor::Stand::Collision::ExistingProxy) continue;
            const auto Art=Arbor::Stand::Asset(Row.Form);
            if (!Art || Art->Fallback.ResolveObject()!=Stock.GetStaticMesh()) return false;
            const auto Tree=[&](){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if constexpr (std::is_same_v<BatchType,Biosphere::Regional::RegionalBatch>)
                    return Biosphere::Regional::TrunkCandidate(Region(Island),Row,*Art,Batch.Input);
                else
#endif
                    return Biosphere::Regional::TrunkCandidate(Region(Island),Row,*Art);
            }();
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if constexpr (std::is_same_v<BatchType,Biosphere::Regional::RegionalBatch>)
            Display=Arbor::Pilot::StageUpland(Island,Batch,Authorized);
        else
#endif
            Display=Batch.IsExtension() ? Arbor::Pilot::StageExtension(Island,Batch,Authorized)
                                        : Arbor::Pilot::Stage(Island,Batch,Authorized);
        if (!Display.IsValid()) return false;
        // Only publish the count after every authorized pose has a body.
        VerifiedBodies=Poses.Num();
        return true;
    }

};

struct FStandTrial : FStandLayer
{
    TUniquePtr<Biosphere::Regional::FPilot> Job;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TUniquePtr<Biosphere::Regional::FWestStand> West;
    TUniquePtr<Biosphere::Regional::FUplandStand> Upland;
    FStandLayer Extension;
    TUniquePtr<FCoveSupports> Supports;
    uint64 Token=0;
    Biosphere::Regional::SurveyStock Frozen{};

    // Only the isolated 205 walk can extend its opening. FPilot::Resolve
    // validates the producer, two rock groups, recipe and current origin.
    // All original arrays remain frozen here until both jobs have resolved.
    template<class Scene>
    const Biosphere::Regional::RegionalBatch* ExtendUpland(const Scene& S,
        const Biosphere::Regional::PilotBatch& Opening,bool Cleared,double Start,bool& Pending)
    {
        using namespace Biosphere::Regional;
        const TCHAR* Args=FCommandLine::Get();
        if (!Cleared || West || Supports || !FApp::IsUnattended() ||
            !FParse::Param(Args,TEXT("UplandStand")) || !FParse::Param(Args,TEXT("ValleyFooting")) ||
            !FParse::Param(Args,TEXT("SaveToUserDir")) ||
            (FParse::Param(Args,TEXT("BookRoute")) && !FParse::Param(Args,TEXT("UplandLook"))) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty() ||
            S.Digest!=0x1d843395u || !UplandStock(S) || S.RockGroup!=2) return nullptr;
        const auto Stock=FCoveStock<Scene>{S}.Counts(true);
        if (!Stock.Valid()) return nullptr;
        if (!Token)
        {
            static uint64 Serial=0;
            Token=++Serial;
            Frozen=Stock;
            Upland=MakeUnique<FUplandStand>();
        }
        if (!Upland || Stock!=Frozen) return nullptr;
        const UplandPermit Permit{Opening.Input,Token,Opening.Input.Edits,true,Cleared};
        const auto State=Upland->Advance(S,*Job,Cleared,Permit,Start);
        Pending=State!=Phase::Ready && State!=Phase::Fallback;
        return State==Phase::Ready ? Upland->Resolve(S,*Job,Cleared,Permit) : nullptr;
    }

    // One fresh, unedited menu destination. Live revalidation is done before
    // every quantum while the opening job still owns the entire stock prefix.
    template<class Scene>
    const Biosphere::Regional::PilotBatch* Extra(const Scene& S,
        const Biosphere::Regional::PilotBatch& Opening,bool Cleared,double Start,bool& Pending)
    {
        using namespace Biosphere::Regional;
        const TCHAR* Args=FCommandLine::Get();
        const bool WestTest=FParse::Param(Args,TEXT("CoveWest"));
        const bool StandTest=FParse::Param(Args,TEXT("CoveSupports"));
        if (!Cleared || WestTest==StandTest || !FApp::IsUnattended() ||
            FParse::Param(Args,TEXT("CoveWestControl")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
            FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty() ||
            !FParse::Param(Args,TEXT("BookRoute")) || !FParse::Param(Args,TEXT("CoveMenuReview")) ||
            !FParse::Param(Args,TEXT("WaymarkTest")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
            FParse::Param(Args,TEXT("LoadWaymark")) || FParse::Param(Args,TEXT("VerdantGenesis")) ||
            S.Owner->GetNetMode()!=NM_Standalone || !S.Owner->IsVerdantCove()) return nullptr;
        const auto Stock=FCoveStock<Scene>{S}.Counts();
        // Creek shingle uses the same mesh as the large boulders. Both
        // independently block placement, regardless of HISM discovery order.
        const int A=Stock.Rocks[0], B=Stock.Rocks[1];
        const bool Complete=S.RockGroup==2 && ((A==1032 && B==1542) || (B==1032 && A==1542));
        if (!Stock.Valid() || Stock.Trunks!=5395 || !Complete || Stock.Plants[24]!=1200)
        {
            UE_LOG(LogTemp,Warning,TEXT("COVE_STOCK valid=%d trees=%d groups=%d stones=%d,%d scarps=%d"),
                int(Stock.Valid()),Stock.Trunks,S.RockGroup,A,B,Stock.Plants[24]);
            return nullptr;
        }
        if (!Token)
        {
            static uint64 Serial=0; // game thread, new serial on each stand
            Token=++Serial;
            Frozen=Stock;
            if (StandTest) Supports=MakeUnique<FCoveSupports>();
            else West=MakeUnique<FWestStand>();
        }
        if (Stock!=Frozen) return nullptr;
        if (StandTest)
        {
            const auto Result=Supports->Advance(S,*Job,Opening,Token,Cleared,Start);
            Pending=Result==SurveyStage::Pending;
            if (Result==SurveyStage::Rejected)
            {
                UE_LOG(LogTemp,Warning,TEXT("COVE_SUPPORTS rejected visits=%d contacts=%d"),Supports->Visits,Supports->Samples.Num());
                Supports.Reset();
            }
            return nullptr;
        }
        const WestPermit Permit{Opening.Input,Token,Opening.Input.Edits,true,Cleared};
        const auto State=West->Advance(S,*Job,Cleared,Permit,Start);
        Pending=State!=Phase::Ready && State!=Phase::Fallback;
        if (State!=Phase::Ready)
        {
            if (!Pending) UE_LOG(LogTemp,Warning,TEXT("COVE_STOCK no extension permit=%d"),int(Permit.Valid()));
            return nullptr;
        }
        const auto* Candidate=West->Resolve(S,*Job,Cleared,Permit);
        if (!Candidate || Candidate->Trees().size()!=17 || Candidate->Physical!=15 ||
            Candidate->Plants().size()!=605) return nullptr;
        const PilotProof Proof(*Candidate);
        return Proof.Ids==0x6b8a90af0e069305ull && Proof.Trunks==0x74d7b3b70f98e90dull &&
            Proof.Full==0xeb20d869cb5c3874ull ? Candidate : nullptr;
    }
#endif
    void Cancel()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Upland.Reset();
        West.Reset();
        Supports.Reset();
        Token=0;
        Frozen={};
#endif
        Job.Reset();
    }
    void Clear()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Extension.Clear();
#endif
        Cancel();
        FStandLayer::Clear();
    }
    void Weather(const FLinearColor& Wind,float Epoch,float Response,float Wetness)
    {
        FStandLayer::Weather(Wind,Epoch,Response,Wetness);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Extension.Weather(Wind,Epoch,Response,Wetness);
#endif
    }

    template<class Scene>
    bool Advance(Scene& S,bool Cleared,double Start,int32 FirstHerb)
    {
        if (!Job) return false;
        using EStage=Biosphere::Regional::Phase;
        // Capture only resumes after the pilot has resolved the frozen stand.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const auto Status=(Supports || Upland) ? EStage::Ready : Job->Advance(S,Cleared,Start);
#else
        const auto Status=Job->Advance(S,Cleared,Start);
#endif
        if (Status!=EStage::Ready && Status!=EStage::Fallback) return true;
        const auto* Batch=Job->Resolve(S,Cleared);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        bool Pending=false;
        const auto* Added=Batch ? Extra(S,*Batch,Cleared,Start,Pending) : nullptr;
        if (Pending) return true;
        const auto* RegionalAddition=Batch && !Added ? ExtendUpland(S,*Batch,Cleared,Start,Pending) : nullptr;
        if (Pending) return true;
#endif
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
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Supports) Supports->Report();
        if (RegionalAddition)
        {
            if (Extension.Register(*S.Owner.Get(),*S.Stock.Get(),*RegionalAddition))
            {
                for (const auto& Herb:RegionalAddition->Plants())
                    S.Plants[FirstHerb+int(Herb.Kind)].Add(Biosphere::Pose(Herb));
                UE_LOG(LogTemp,Display,TEXT("VALLEY_UPLAND proxies=%d herbs=%d"),
                    Extension.VerifiedBodies,int(RegionalAddition->Plants().size()));
            }
            else Extension.Clear();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("UplandStand")) && !Extension.Display)
            UE_LOG(LogTemp,Warning,TEXT("VALLEY_UPLAND retained opening only"));
        if (Added)
        {
            if (Extension.Register(*S.Owner.Get(),*S.Stock.Get(),*Added))
            {
                for (const auto& Herb:Added->Plants())
                    S.Plants[FirstHerb+int(Herb.Kind)].Add(Biosphere::Pose(Herb));
                UE_LOG(LogTemp,Display,TEXT("VALLEY_WEST proxies=%d herbs=%d"),
                    Added->Physical,int(Added->Plants().size()));
            }
            else Extension.Clear();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("CoveWest")) && !Extension.Display)
            UE_LOG(LogTemp,Warning,TEXT("VALLEY_WEST retained opening only"));
#endif
        Cancel();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("UplandStand")) ||
            FParse::Param(FCommandLine::Get(),TEXT("UplandLook")))
            UE_LOG(LogTemp,Display,TEXT("VALLEY_STAND registered=%d additional=%d step_ms=%.4f"),
                VerifiedBodies,Extension.VerifiedBodies,(FPlatformTime::Seconds()-Start)*1000.);
#endif
        return false;
    }
};
}

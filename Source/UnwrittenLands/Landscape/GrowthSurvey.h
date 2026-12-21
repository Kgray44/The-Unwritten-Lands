#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Verdant/UpperInputs.h"
#include "../Verdant/Biosphere/ReiterationBatches.h"

// Read-only on a fresh, isolated Wildwood crossing. The input stamps name
// observations of the current world. They confer no rights to grow or save.
namespace Living::Upper
{
namespace W=Verdant::Biosphere::Woodland;
namespace R=W::ReiterationTrial;
using Inputs=Verdant::Wildwood::FUpperInputs;

struct FSurvey
{
    R::Plan Growth;
    R::Ticket Key{};
    TWeakObjectPtr<AIsland> Owner;
    TSharedPtr<const Inputs> OriginalDraws;
    TArray<int32> Ordinals;
    TMap<uint32,int32> Counts;
    TMap<uint32,uint32> Poses;
    TMap<uint32,FString> Models;
    TMap<uint64,TArray<double>> LowerRoom;
    mutable uint32 Proposals=0;
    mutable uint32 RejectedByFloor=0;
    int BuildTicks=0;
    bool Started=false,Done=false;

    static uint32 Habitat(const AIsland& A)
    {
        const auto& Data=A.RegionalProfiles();
        return FCrc::MemCrc32(&Data,sizeof(Data));
    }

    bool Current(const R::Ticket& K,const R::Baseline& B) const
    {
        const auto* A=Owner.Get();
        return K==Key && K.SurveyOnly && A && A->Ready && A->GetNetMode()==NM_Standalone &&
            OriginalDraws && A->WorldId==OriginalDraws->World && A->UpperInputs==OriginalDraws &&
            A->ReadyValley()==&B.Land && A->ReadyCanopy()==&B.Parents &&
            A->MidstoryStand.Get()==&B.Belt && A->CanopyRegions.Get()==&B.Habitat &&
            &A->RegionalProfiles()==&B.Profiles && Habitat(*A)==K.Habitat &&
            A->Recipe.BankEdition==0 && A->Recipe.ForestVersion==B.Version &&
            B.Display==OriginalDraws->Identity && B.Land.Digest==K.Surface &&
            B.Parents.Snapshot()==W::SugarStand::Snapshot && A->WildwoodBodies()==8594;
    }

    bool Original(const R::Ticket& K,unsigned I,const W::Belt::Row& Row,unsigned Group,std::string_view Mesh) const
    {
        const int32 Index=int32(I);
        if (K!=Key || !Ordinals.IsValidIndex(Index)) return false;
        const auto& Item=OriginalDraws->Order[Index];
        const auto& P=Row.Tree;
        const auto* Name=Models.Find(Group);
        if (Item.Key!=P.Id || Item.Value!=Group || !Name || Mesh!=TCHAR_TO_UTF8(**Name)) return false;
        const auto* B=OriginalDraws->Draws.FindChecked(Group).Component.Get();
        FTransform T;
        if (!B || !B->GetInstanceTransform(Ordinals[Index],T,false) || !T.IsValid()) return false;
        const FTransform Source(FRotator(0.,P.Yaw,0.),FVector(P.X,P.Y,P.Z)*100.,FVector(P.Scale));
        return T.Equals(Source,.025) && T.GetRotation().Equals(Source.GetRotation(),.00001) &&
            T.GetScale3D().Equals(Source.GetScale3D(),.00001);
    }

    std::optional<bool> Lower(const R::Ticket& K,const R::Offer& Offer,std::span<const R::Disc> Parts) const
    {
        const auto* Gaps=LowerRoom.Find(Offer.Tree.Id);
        if (K!=Key || Parts.empty() || !Gaps || Gaps->Num()!=8 || Offer.Sector>=8) return {};
        const double Gap=(*Gaps)[Offer.Sector];
        if (!FMath::IsFinite(Gap)) return {};
        // The coarse cells can veto a possible contact. Even a positive
        // gap still needs physical and habitat approval outside this survey.
        if (Gap<=.00001) {++RejectedByFloor;return false;}
        return true;
    }

    std::optional<bool> Screen(const R::Ticket& K,const R::Offer&,std::span<const R::Disc> Parts,R::Phase Phase) const
    {
        if (K!=Key || Phase!=R::Phase::Nomination) return {};
        for (const auto& D:Parts)
            if (!OriginalDraws->Clear(D.X,D.Y,D.R+R::Guard)) return false;
        // No claim about final upper water, sockets, occupied corridors
        // or permissions. Unknowns can only enter the detached contest.
        return {};
    }

    bool IncludeBlockedCells() const {return false;}
    void CellsAt(const R::Ticket&,const R::Offer&,std::span<const R::Cell>) const {}
    void Blocked(const R::Ticket&,const R::Offer&,uint64) const {}
    void Report(const R::Ticket&,const R::Offer& P,R::Result Result) const
    {
        if (Result==R::Result::Unknown || Result==R::Result::Offered) return;
        ++Proposals;
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_FORK id=%llu key=%u ordinal=%u carrier=%u sector=%u result=%u"),
            uint64(P.Tree.Id),P.Owner.Group,P.Owner.Ordinal,P.Owner.Carrier,P.Sector,unsigned(Result));
    }

    bool Draws(const AIsland& A,bool Bind)
    {
        if (OriginalDraws->Draws.Num()!=22 || Counts.Num()!=22) return false;
        for (const auto& Entry:OriginalDraws->Draws)
        {
            const auto* N=Counts.Find(Entry.Key);
            const auto& Source=Entry.Value;
            auto* B=Source.Component.Get();
            if (!B || !B->IsRegistered() || !B->IsVisible() || !Source.Mesh.IsValid() ||
                !Source.Material.IsValid() || B->GetStaticMesh().Get()!=Source.Mesh.Get() ||
                B->GetMaterial(0)!=Source.Material.Get() ||
                B->IsAsyncBuilding() || !B->IsTreeFullyBuilt() || B->GetOwner()!=&A ||
                !B->GetComponentTransform().Equals(A.GetActorTransform(),.0001) ||
                !N || B->GetInstanceCount()!=*N || B->PerInstanceSMData.Num()!=*N) return false;
            const auto& Data=B->PerInstanceSMData;
            const auto Crc=FCrc::MemCrc32(Data.GetData(),int32(Data.Num()*sizeof(FInstancedStaticMeshInstanceData)));
            const FString Model=B->GetStaticMesh()->GetName();
            if (Bind)
            {
                Models.Add(Entry.Key,Model);
                Poses.Add(Entry.Key,Crc);
                Key.Assets=(Key.Assets^Entry.Key^Crc^GetTypeHash(Model))*1099511628211ull;
            }
            else if (Models.FindChecked(Entry.Key)!=Model || Poses.FindChecked(Entry.Key)!=Crc) return false;
        }
        return true;
    }

    template<class Floor>
    bool Tick(AIsland& A,const Floor& Layer)
    {
        if (!A.ReadyValley() || !A.ReadyCanopy() || !A.MidstoryStand || !A.CanopyRegions || !A.UpperInputs) return false;
        const R::Baseline B{*A.ReadyValley(),*A.ReadyCanopy(),*A.MidstoryStand,*A.CanopyRegions,
            A.RegionalProfiles(),unsigned(A.Recipe.ForestVersion),A.UpperInputs->Identity};
        if (!Started)
        {
            // Initial HISM building can outlive lower-layer submission. A
            // rebuild after binding invalidates the observation instead.
            for (const auto& Draw:A.UpperInputs->Draws)
            {
                const auto* Bunch=Draw.Value.Component.Get();
                if (!Bunch || !Bunch->IsRegistered()) return false;
                if (Bunch->IsAsyncBuilding() || !Bunch->IsTreeFullyBuilt()) return ++BuildTicks<=180;
            }
            Started=true;
            OriginalDraws=A.UpperInputs;
            Owner=&A;
            if (LowerRoom.Num()!=1260 || OriginalDraws->Order.Num()!=8922 || OriginalDraws->Holds.IsEmpty()) return false;
            for (const auto& Row:OriginalDraws->Order) Ordinals.Add(Counts.FindOrAdd(Row.Value)++);
            const uint64 Gen=(uint64(A.WorldId.A^A.WorldId.C)<<32)|(A.WorldId.B^A.WorldId.D);
            Key={R::Palmar,Gen,B.Parents.Snapshot(),A.Digest,B.Land.Producer,Habitat(A),B.Display,11202,true};
            for (const auto& G:Layer.Groups) Key.Claims=(Key.Claims^G.Poses^uint64(G.Count))*1099511628211ull;
            for (const auto& Cell:OriginalDraws->Holds)
                Key.Water=(Key.Water^FCrc::MemCrc32(Cell.Value.GetData(),int32(Cell.Value.Num()*sizeof(FVector))))*1099511628211ull;
            if (!Draws(A,true) || !Growth.Begin(Key,B,*this)) return false;
        }
        if (!Current(Key,B) || !Growth.Step(Key,8,*this)) return false;
        if (!Growth.Ready()) return true;
        if (!Draws(A,false)) return false;
        const auto Layout=R::Batches::Stage(Growth,Key,B,*this);
        const auto Stats=Growth.Totals();
        if (!Layout || Growth.Certified(Key,*this) || Stats.Directions!=10080 || Stats.Candidates!=Proposals ||
            Stats.Unknown!=Stats.Contested+Stats.Selected || Stats.Lower!=RejectedByFloor) return false;
        for (const auto& Batch:Layout->Draws)
        {
            unsigned Index=0;
            for (const auto& M:Batch.Members)
            {
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_FORK_BATCH id=%llu key=%u ordinal=%u row=%u carrier=%u mesh=%s index=%u"),
                    uint64(OriginalDraws->Order[int32(M.Row)].Key),M.Group,M.Ordinal,M.Row,M.Carrier,
                    UTF8_TO_TCHAR(Batch.Mesh.data()),Index);
                ++Index;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_FORK_DONE directions=%u stem=%u head=%u lower=%u proposals=%u opening=%u ground=%u map=%u contested=%u provisional=%u draws=%u live=0"),
            Stats.Directions,Stats.Stem,Stats.Head,Stats.Lower,Proposals,Stats.Open,Stats.Ground,Stats.Rights,
            Stats.Contested,Stats.Selected,Layout->Nonempty());
        Done=true;
        return true;
    }
};
}
#endif

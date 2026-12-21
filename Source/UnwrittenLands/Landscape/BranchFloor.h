#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Verdant/Arbor/Reiteration.h"
#include "../Verdant/Biosphere/BeltMix.h"
#include "GrowthSurvey.h"

// Measurement only. World-aligned 2 m cells can overreport conflicts.
// This cannot grant a limb or substitute for the packed-instance checks.
namespace Living
{
struct FBranchFloor
{
    static constexpr int Side=513;
    static constexpr double Pad=.50+.075+.048; // lower motion hypothesis, gap, two registration pads
    struct FGroup
    {
        TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Mesh;
        TWeakObjectPtr<UStaticMesh> Art;
        FBox Bounds;
        int Count;
        uint32 Poses;
    };
    TArray<FGroup> Groups;
    TArray<double> Top;
    TUniquePtr<Upper::FSurvey> Survey;
    int BatchIndex=0,Ordinal=0,Young=0,Older=0,Rows=0,Vaults=0,Reaches=0;
    bool Finished=false;
    const Verdant::Biosphere::Woodland::BeltMix* Source=nullptr;

    void Stop(int Reason)
    {
        Finished=true;
        Top.Empty();
        UE_LOG(LogTemp,Warning,TEXT("WOODLAND_HEADROOM_INVALID reason=%d batch=%d row=%d"),Reason,BatchIndex,Rows);
    }

    template<class Visit>
    static void Cells(double X0,double Y0,double X1,double Y1,Visit Fn)
    {
        const auto Index=[](double P){return FMath::Clamp(FMath::FloorToInt(.5*P+.5)+256,0,Side-1);};
        const int Right=Index(X1),Last=Index(Y1);
        for (int J=Index(Y0);J<=Last;++J)
            for (int I=Index(X0);I<=Right;++I) Fn(J*Side+I);
    }

    template<class Tree>
    double Gap(const Tree& P,unsigned Sector) const
    {
        namespace R=Verdant::Arbor::Reiteration;
        const auto F=*R::Resolve(11000u+P.Form,Sector);
        const double K=P.Scale,Theta=FMath::DegreesToRadians(double(P.Yaw));
        const double C=K*FMath::Cos(Theta),D=K*FMath::Sin(Theta);
        const auto At=[&](double X,double Y,double Z){
            return FVector(P.X+C*X-D*Y,P.Y+D*X+C*Y,P.Z+K*Z);};
        double Available=999.;
        const auto Probe=[&](FVector A,FVector B,double Radius,double Down)
        {
            const double Rm=Radius*K,Low=FMath::Min(A.Z,B.Z)-Down*K;
            Cells(FMath::Min(A.X,B.X)-Rm,FMath::Min(A.Y,B.Y)-Rm,
                  FMath::Max(A.X,B.X)+Rm,FMath::Max(A.Y,B.Y)+Rm,
                  [&](int I){Available=FMath::Min(Available,Low-Top[I]);});
        };
        const auto H=At(F.Head.X,F.Head.Y,F.Head.LowM);
        Probe(H,H,F.Head.RadiusM,0.);
        FVector From=At(F.Path[0].X,F.Path[0].Y,F.Path[0].Z);
        for (unsigned I=1;I<F.Path.size();++I)
        {
            const auto& Q=F.Path[I];
            const FVector To=At(Q.X,Q.Y,Q.Z);
            for (int J=0;J<4;++J)
                Probe(FMath::Lerp(From,To,J*.25),FMath::Lerp(From,To,(J+1)*.25),R::StemRadiusM,R::StemHalfM);
            From=To;
        }
        return Available;
    }

    template<class Stand>
    void Step(const Stand& S)
    {
        if (Finished) return;
        auto* A=S.Owner.Get();
        if (!A || S.Digest!=0x845b1ddbu || A->GetNetMode()!=NM_Standalone ||
            A->Recipe.ForestVersion!=2 || !A->ReadyCanopy() || A->ReadyCanopy()->Snapshot()!=0x7a44f0a524e30890ull ||
            !A->MidstoryStand || A->MidstoryStand->Rows().size()!=8922 ||
            !Verdant::Wildwood::ReviewLayer(TEXT("LivingCanopyWalk")) ||
            !Verdant::Wildwood::ReviewLayer(TEXT("PalmateCanopy")) || S.Batches.Num()!=S.BatchKeys.Num()) return Stop(1);
        if (Top.IsEmpty())
        {
            Source=A->MidstoryStand.Get();
            if (Verdant::Wildwood::ReviewLayer(TEXT("MapleGrowth")))
            {
                if (!A->UpperInputs || !A->CanopyRegions) return Stop(12);
                Survey=MakeUnique<Upper::FSurvey>();
            }
            Top.Init(-1.e6,Side*Side);
        }
        if (Source!=A->MidstoryStand.Get()) return Stop(2);
        const int Count=S.Batches.Num()+S.YoungBatches.Num();
        const auto Get=[&](int I){return I<S.Batches.Num() ? S.Batches[I].Get() : S.YoungBatches[I-S.Batches.Num()].Get();};
        const auto Valid=[&](const auto* B){return B && B->IsRegistered() && B->GetOwner()==A &&
            B->IsVisible() && B->GetStaticMesh() && B->GetComponentTransform().Equals(A->GetActorTransform(),.0001) &&
            B->PerInstanceSMData.Num()==B->GetInstanceCount();};
        const auto Crc=[](const auto* B){const auto& Data=B->PerInstanceSMData;
            return FCrc::MemCrc32(Data.GetData(),int32(Data.Num()*sizeof(FInstancedStaticMeshInstanceData)));};
        int Budget=4096;
        while (BatchIndex<Count && Budget>0)
        {
            const bool IsYoung=BatchIndex>=S.Batches.Num();
            if (!IsYoung && S.BatchKeys[BatchIndex]<5) {++BatchIndex;continue;}
            auto* B=Get(BatchIndex);
            if (!Valid(B)) return Stop(3);
            if (!B->IsTreeFullyBuilt() || B->IsAsyncBuilding()) return;
            if (!Ordinal)
            {
                const FBox Box=B->GetStaticMesh()->GetBoundingBox();
                if (!Box.IsValid || Box.Min.ContainsNaN() || Box.Max.ContainsNaN()) return Stop(4);
                Groups.Add(FGroup{B,B->GetStaticMesh().Get(),Box,B->GetInstanceCount(),Crc(B)});
            }
            const auto& G=Groups.Last();
            if (G.Mesh.Get()!=B || G.Count!=B->GetInstanceCount()) return Stop(5);
            while (Ordinal<G.Count && Budget>0)
            {
                FTransform T;
                if (!B->GetInstanceTransform(Ordinal,T,false) || !T.IsValid()) return Stop(6);
                const FBox Box=G.Bounds.TransformBy(T);
                const FVector Lo=Box.Min*.01-FVector(Pad),Hi=Box.Max*.01+FVector(Pad);
                if (Lo.ContainsNaN() || Hi.ContainsNaN()) return Stop(7);
                Cells(Lo.X,Lo.Y,Hi.X,Hi.Y,[&](int I){Top[I]=FMath::Max(Top[I],Hi.Z);});
                ++Ordinal;
                --Budget;
            }
            if (Ordinal<G.Count) return;
            (IsYoung ? Young : Older)+=G.Count;
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_LAYER group=%d young=%d n=%d crc=%08x mesh=%s"),
                Groups.Num()-1,int(IsYoung),G.Count,G.Poses,*G.Art->GetName());
            Ordinal=0;
            ++BatchIndex;
        }
        if (BatchIndex!=Count) return;
        if (Young!=4858 || Older<64119 || S.Batches.Num()!=77 || S.Count!=81399) return Stop(8);
        const auto StandRows=A->MidstoryStand->Rows();
        int Remaining=32;
        while (Rows<8922 && Remaining>0)
        {
            const auto& Row=StandRows[Rows++];
            const auto& T=Row.Tree;
            if (!Row.Slope || (T.Form!=202 && T.Form!=203)) continue;
            (T.Form==202 ? Vaults : Reaches)++;
            FString Values;
            auto* Room=Survey ? &Survey->LowerRoom.FindOrAdd(T.Id) : nullptr;
            for (unsigned K=0;K<8;++K)
            {
                const double Z=Gap(T,K);
                if (Room) Room->Add(Z);
                Values+=FString::Printf(TEXT("%s%.5f"),K ? TEXT(",") : TEXT(""),Z);
            }
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_HEADROOM id=%llu group=%u gaps=%s"),uint64(T.Id),11000u+T.Form,*Values);
            --Remaining;
        }
        if (Rows!=8922) return;
        if (Survey)
        {
            if (!Survey->Tick(*A,*this)) return Stop(13);
            if (!Survey->Done) return;
            Survey.Reset();
        }
        int N=0;
        for (int I=0;I<Count;++I)
        {
            if (I<S.Batches.Num() && S.BatchKeys[I]<5) continue;
            auto* B=Get(I);
            if (!Valid(B) || !Groups.IsValidIndex(N)) return Stop(9);
            const auto& G=Groups[N++];
            if (G.Mesh.Get()!=B || G.Art.Get()!=B->GetStaticMesh().Get() || G.Count!=B->GetInstanceCount() ||
                !B->IsTreeFullyBuilt() || B->IsAsyncBuilding() || G.Poses!=Crc(B) ||
                !(G.Bounds==B->GetStaticMesh()->GetBoundingBox())) return Stop(10);
        }
        if (N!=Groups.Num() || Vaults!=955 || Reaches!=305) return Stop(11);
        Finished=true;
        Top.Empty();
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_HEADROOM_DONE groups=%d older=%d young=%d vault=955 reach=305 pad_m=0.623"),N,Older,Young);
    }
};
}
#endif

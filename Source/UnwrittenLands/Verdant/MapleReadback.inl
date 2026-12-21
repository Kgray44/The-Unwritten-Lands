// Development Editor only. Included after MaplePhase.h and the bank review.
// Keep packed observations independent of acceptance and of the timing route.
#include "CanopyReadback.h"
#include "Containers/Ticker.h"

namespace Verdant::Wildwood
{
struct FMapleReadback
{
    using FBatch=UHierarchicalInstancedStaticMeshComponent;
    struct FDraw
    {
        TWeakObjectPtr<FBatch> Group;
        TWeakObjectPtr<UStaticMesh> Mesh;
        TWeakObjectPtr<UMaterialInterface> Material;
        unsigned Key;
        int32 Seed,Count;
        TArray<int32> RenderRows;
        FPrimitiveComponentId Component;
    };
    TWeakObjectPtr<AIsland> Island;
    TWeakPtr<Biosphere::Woodland::Canopy> Parents;
    FGuid World;
    TArray<FDraw> Draws;
    TArray<float> Observed;
    int32 Age=0,Index=0;
    double MaxPivotCm=0.,MaxAxis=0.;
    bool Custom=false,InFlight=false,Failed=false;

    bool Current() const
    {
        const auto* A=Island.Get();
        const auto P=Parents.Pin();
        return A && A->GetWorld() && A->WorldId==World && A->Ready && A->Digest==0x845b1ddbu &&
            A->GetNetMode()==NM_Standalone && P && P.Get()==A->ReadyCanopy() &&
            P->Snapshot()==0x7a44f0a524e30890ull;
    }

    bool Stable(const FDraw& D) const
    {
        auto* B=D.Group.Get();
        return B && B->IsRegistered() && B->GetOwner()==Island.Get() && B->IsVisible() &&
            !B->IsAsyncBuilding() && B->IsTreeFullyBuilt() && D.Mesh.IsValid() &&
            B->GetStaticMesh()==D.Mesh.Get() && D.Material.IsValid() && B->GetMaterial(0)==D.Material.Get() &&
            B->InstancingRandomSeed==D.Seed && B->AdditionalRandomSeeds.IsEmpty() &&
            B->GetInstanceCount()==D.Count && B->NumCustomDataFloats==int32(Custom) &&
            B->PerInstanceSMCustomData.Num()==int32(Custom)*D.Count &&
            B->GetPrimitiveSceneId()==D.Component && D.Component.IsValid();
    }

    bool Accept(const TArray<FMatrix>& Frames,const TArray<CanopyReview::FPhase>& Values,int32 Expected)
    {
        if (!Current() || Frames.Num()!=Expected || Values.Num()!=Expected) return false;
        const FDraw& D=Draws[Index];
        if (!Stable(D)) return false;
        auto* B=D.Group.Get();
        for (int32 I=0;I<Frames.Num();++I)
        {
            const int32 K=Observed.Num();
            const auto& V=Values[I];
            FTransform T;
            if (B->GetRenderIndex(K)!=D.RenderRows[K] || !B->GetInstanceTransform(K,T,true) || !T.IsValid() ||
                Frames[I].ContainsNaN() || V.Channels!=float(Custom)) return false;
            const auto Actual=T.ToMatrixWithScale();
            MaxPivotCm=FMath::Max(MaxPivotCm,FVector::Dist(Actual.GetOrigin(),Frames[I].GetOrigin()));
            for (const auto Axis:{EAxis::X,EAxis::Y,EAxis::Z})
                MaxAxis=FMath::Max(MaxAxis,FVector::Dist(Actual.GetScaledAxis(Axis),Frames[I].GetScaledAxis(Axis)));
            if (MaxPivotCm>.2 || MaxAxis>.002 || (Custom && V.Custom!=B->PerInstanceSMCustomData[K])) return false;
            Observed.Add(Custom ? V.Custom : V.Random);
        }
        if (Observed.Num()==D.Count)
        {
            FRandomStream Stream(D.Seed);
            int32 Mismatches=0;
            for (float Value:Observed) Mismatches+=int32(Value!=Stream.GetFraction());
            UE_LOG(LogTemp,Display,TEXT("WOODLAND_PHASE_GPU key=%u custom=%d n=%d seed=%d crc=%08x changed=%d pivot_cm=%.6f axis=%.8f"),
                D.Key,int32(Custom),D.Count,D.Seed,FCrc::MemCrc32(Observed.GetData(),D.Count*sizeof(float)),
                Mismatches,MaxPivotCm,MaxAxis);
            if (Mismatches) return false;
            Observed.Reset();
            ++Index;
        }
        return true;
    }

    static void Queue(TSharedRef<FMapleReadback> Audit)
    {
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Audit](float)
        {
            if (Audit->InFlight) return true;
            if (Audit->Failed || ++Audit->Age>480 || !Audit->Island.IsValid() || !Audit->Parents.IsValid())
            {
                UE_LOG(LogTemp,Warning,TEXT("WOODLAND_PHASE_INVALID group=%d read=%d"),Audit->Index,Audit->Observed.Num());
                return false;
            }
            if (Audit->Age<90 || !Audit->Current()) return true;
            if (!Audit->Index && Audit->Observed.IsEmpty())
            {
                for (auto& D:Audit->Draws)
                {
                    auto* B=D.Group.Get();
                    if (!B) return true;
                    D.Component=B->GetPrimitiveSceneId();
                    if (!Audit->Stable(D)) return true;
                }
                for (auto& D:Audit->Draws)
                {
                    TBitArray<> Used(false,D.Count);
                    for (int32 I=0;I<D.Count;++I)
                    {
                        const int32 K=D.Group->GetRenderIndex(I);
                        if (K<0 || K>=D.Count || Used[K]) {Audit->Failed=true;return true;}
                        Used[K]=true;
                        D.RenderRows.Add(K);
                    }
                }
            }
            if (Audit->Index==Audit->Draws.Num())
            {
                uint32 Seen=0;
                for (const auto& D:Audit->Draws)
                {
                    if (!Audit->Stable(D)) {Audit->Failed=true;return true;}
                    for (int32 I=0;I<D.Count;++I)
                        if (D.Group->GetRenderIndex(I)!=D.RenderRows[I]) {Audit->Failed=true;return true;}
                    for (uint32 I=0;I<UE_ARRAY_COUNT(FMapleCalibration::Groups);++I)
                    {
                        const auto& Spec=FMapleCalibration::Groups[I];
                        if (Spec.Key==D.Key && Spec.Count==D.Count) Seen|=1u<<I;
                    }
                }
                if (Seen!=127 || Audit->Index!=7) {Audit->Failed=true;return true;}
                UE_LOG(LogTemp,Display,TEXT("WOODLAND_PHASE_DONE custom=%d groups=7"),int32(Audit->Custom));
                return false;
            }
            const auto& D=Audit->Draws[Audit->Index];
            if (!Audit->Stable(D)) {Audit->Failed=true;return true;}
            const int32 First=Audit->Observed.Num(),N=FMath::Min(512,D.Count-First);
            TArray<CanopyReview::FSlot> Slots;
            for (int32 I=0;I<N;++I) Slots.Add(CanopyReview::FSlot{D.Component,D.RenderRows[First+I],D.Count});
            Audit->InFlight=true;
            CanopyReview::ReadPhases(Audit->Island->GetWorld()->Scene,MoveTemp(Slots),
                [Audit,N](TArray<FMatrix> Frames,TArray<CanopyReview::FPhase> Values)
                {
                    Audit->Failed=!Audit->Accept(Frames,Values,N);
                    Audit->InFlight=false;
                });
            return true;
        }));
    }
};
}

// Included by Wildwood.cpp for a leased Development Editor session only.
#include "CanopyReadback.h"
#include "Containers/Ticker.h"

namespace RiverSurvey
{
namespace W=Verdant::Biosphere::Woodland;
using Batch=UHierarchicalInstancedStaticMeshComponent;
using Plan=W::BankStand;
struct FRow
{
    Verdant::Wildwood::Stem Tree;
    TWeakObjectPtr<Batch> Display;
    TWeakObjectPtr<UStaticMesh> Mesh;
    int32 Body,Visual;
    CanopyReview::FSlot Slot;
};

struct FStand
{
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<Batch> Physics;
    TWeakObjectPtr<UStaticMesh> Carrier;
    TWeakPtr<W::Canopy> Canopy;
    FGuid World;
    uint64 Stamp=0;
    TArray<FRow> Rows;
    int32 Age=0;

    bool Current() const
    {
        auto* A=Island.Get();
        const auto C=Canopy.Pin();
        auto* B=Physics.Get();
        return A && A->GetWorld() && A->WorldId==World && A->Recipe.BankEdition==1 &&
            A->Digest==0x845b1ddbu && A->Ready && B && A->WildwoodCarrier()==B &&
            B->IsRegistered() && B->GetOwner()==A && B->IsQueryCollisionEnabled() &&
            B->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block &&
            Carrier.IsValid() && B->GetStaticMesh()==Carrier.Get() && C &&
            C.Get()==A->ReadyCanopy() && C->Snapshot()==Stamp && Rows.Num()==108;
    }

    bool Resolve(FRow& Row,bool Bind) const
    {
        auto* G=Row.Display.Get();
        if (!G || !G->IsRegistered() || G->GetOwner()!=Island.Get() || G->IsAsyncBuilding() ||
            !G->IsTreeFullyBuilt() || !Row.Mesh.IsValid() || G->GetStaticMesh()!=Row.Mesh.Get() ||
            !G->IsVisible() || Row.Visual<0 || Row.Visual>=G->GetInstanceCount()) return false;
        const CanopyReview::FSlot Slot{G->GetPrimitiveSceneId(),G->GetRenderIndex(Row.Visual),G->GetInstanceCount()};
        if (!Slot.Component.IsValid() || Slot.Row<0 || Slot.Row>=Slot.Count) return false;
        if (Bind) Row.Slot=Slot;
        return Slot.Component==Row.Slot.Component && Slot.Row==Row.Slot.Row && Slot.Count==Row.Slot.Count;
    }

    void Compare(const TArray<FMatrix>& Frames)
    {
        const bool Same=Current() && Frames.Num()==Rows.Num();
        int32 Verified=0;
        double MaxOffset=0.;
        if (Same)
        {
            auto* Setup=Carrier->GetBodySetup();
            const auto Origin=Island->GetActorTransform();
            for (int32 I=0;I<Rows.Num();++I)
            {
                auto& R=Rows[I];
                if (!Resolve(R,false) || !Setup || Setup->AggGeom.GetElementCount()!=1 ||
                    Setup->AggGeom.SphylElems.Num()!=1 || Frames[I].ContainsNaN()) break;
                const auto& Shape=Setup->AggGeom.SphylElems[0];
                FTransform GT;
                const auto* Body=Physics->GetBodyInstance(NAME_None,false,R.Body);
                if (!Body || !Body->IsValidBodyInstance() || !R.Display->GetInstanceTransform(R.Visual,GT,true)) break;
                auto Actual=Body->GetUnrealWorldTransform().GetRelativeTransform(Origin);
                Actual.SetScale3D(Body->Scale3D);
                const auto Axis=Actual.TransformVectorNoScale(Shape.Rotation.RotateVector(FVector::UpVector));
                const auto& P=R.Tree;
                const auto V=[](FVector A)->W::PlantContact::Vector {return {A.X,A.Y,A.Z};};
                const auto Aligned=[&](const FMatrix& M){
                    return Plan::Aligned(P,{{P.Id,P.Form,V(M.GetOrigin()*.01),V(M.GetScaledAxis(EAxis::X)),
                        V(M.GetScaledAxis(EAxis::Y)),V(M.GetScaledAxis(EAxis::Z))},
                        V(Actual.TransformPosition(Shape.Center)*.01),V(Axis),.01*Shape.Radius*Body->Scale3D.X,
                        .01*(Shape.Length+2.*Shape.Radius)*Body->Scale3D.Z});
                };
                const auto Local=Frames[I]*Origin.ToInverseMatrixWithScale();
                MaxOffset=FMath::Max(MaxOffset,10.*FVector::Dist(Local.GetOrigin(),FVector(P.X,P.Y,P.Z)*100.));
                if (!Aligned(Local) || !Aligned(GT.GetRelativeTransform(Origin).ToMatrixWithScale()))
                {
                    UE_LOG(LogTemp,Warning,TEXT("BANK_FRAME rejected=%llu visual=%d row=%d"),uint64(P.Id),R.Visual,R.Slot.Row);
                    continue;
                }
                ++Verified;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("BANK_GPU world=%s snapshot=%016llx requested=%d received=%d verified=%d max_pivot_mm=%.6f current=%d"),
            *World.ToString(),Stamp,Rows.Num(),Frames.Num(),Verified,MaxOffset,int(Same && Current()));
    }
};

inline void Queue(TSharedRef<FStand> Stand)
{
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Stand](float){
        if (++Stand->Age>600 || !Stand->Island.IsValid() || !Stand->Canopy.IsValid())
        {
            UE_LOG(LogTemp,Warning,TEXT("BANK_GPU expired"));
            return false;
        }
        if (Stand->Age<90 || !Stand->Current() || Stand->Physics->IsAsyncBuilding() ||
            !Stand->Physics->IsTreeFullyBuilt()) return true;
        TArray<CanopyReview::FSlot> Request;
        for (auto& R:Stand->Rows)
        {
            if (!Stand->Resolve(R,true)) return true;
            Request.Add(R.Slot);
        }
        CanopyReview::Read(Stand->Island->GetWorld()->Scene,MoveTemp(Request),
            [Stand](TArray<FMatrix> Frames){Stand->Compare(Frames);});
        return false;
    }));
}
}

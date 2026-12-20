// Development Editor only. Follow the actual admitted ground plants through
// the normal reveal. Never repopulate, move, grant or keep a stand alive.
#include "CanopyReadback.h"

namespace StormPlants
{
namespace U=Verdant::Underwood;
namespace W=Verdant::Biosphere::Woodland;
namespace R=W::Recovery;
namespace SV=Verdant::Relics::Survivor;
using Contact=W::PlantContact;

struct FPlant
{
    R::Entry Entry;
    TWeakObjectPtr<U::Batch> Group;
    TWeakObjectPtr<UStaticMesh> Mesh;
    int32 Count;
    CanopyReview::FSlot Slot;

    bool Resolve(const AIsland& Island,bool First)
    {
        auto* G=Group.Get();
        if (!G || !Mesh.IsValid() || G->GetStaticMesh()!=Mesh.Get() || G->GetOwner()!=&Island ||
            !G->IsRegistered() || !G->IsVisible() || G->bHiddenInGame || G->IsAsyncBuilding() ||
            !G->IsTreeFullyBuilt() || G->IsPSOPrecaching() || G->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
            Count!=G->GetInstanceCount() || Entry.Item>=unsigned(Count)) return false;
        const CanopyReview::FSlot Current{G->GetPrimitiveSceneId(),G->GetRenderIndex(int32(Entry.Item)),Count};
        if (!Current.Component.IsValid() || Current.Row<0 || Current.Row>=Count) return false;
        if (First) Slot=Current;
        return Slot.Component==Current.Component && Slot.Row==Current.Row;
    }
};

struct FSurvey
{
    TArray<FPlant> Plants;
    uint64 Ticket=0;
    bool Complete=false;
    bool Requested=false;
    void Reveal(const U::FLayer& Layer,const Verdant::Relics::Bodies::FTrial& Trial)
    {
        static_assert(U::Slots<=int(R::Slots));
        if (!Layer.Survivors || !Trial.Storm || Trial.Ticket!=Layer.Token || !Layer.GroundVisible ||
            !Layer.Ferns.Finished || !Layer.Shade.Finished) return;
        std::array<unsigned,R::Slots> Counts{};
        for (int K=0;K<U::Slots;++K)
        {
            if (!R::Selected(U::Code(K))) continue;
            auto* G=Layer.Pending[K].Get();
            if (Layer.Poses[K].Num()!=(G ? G->GetInstanceCount() : 0)) return;
            Counts[K]=unsigned(Layer.Poses[K].Num());
        }
        const auto Rows=Layer.Survivors->Nearby(*Trial.Storm,Counts);
        TSet<uint64> Unique;
        for (const auto& E:Rows)
        {
            if (E.Slot>=unsigned(U::Slots) || E.Item>=Counts[E.Slot] ||
                U::Code(int(E.Slot))!=E.Plant.Code || U::Class(int(E.Slot))!=E.Plant.StemClass ||
                Unique.Contains(E.Plant.Id)) return;
            Unique.Add(E.Plant.Id);
            auto* G=Layer.Pending[E.Slot].Get();
            Plants.Add(FPlant{E,G,G->GetStaticMesh(),G->GetInstanceCount(),{}});
        }
        if (!Plants.IsEmpty()) Ticket=Layer.Token;
    }

    template<class StandType>
    bool Current(const StandType& S,AIsland& A) const
    {
        const auto& T=S.WoodTrial;
        return Ticket && S.World==A.WorldId && S.Owner.Get()==&A && S.Digest==A.Digest &&
            S.Revision==A.AuthoredRevision && S.Phase==StandType::Complete &&
            A.Ready && A.ReadyCanopy() && A.ReadyValley() && T.Ticket==Ticket &&
            T.Host.Generation==Ticket && T.Storm && T.Storm->Generation==Ticket &&
            T.Sites && T.CurrentBed(A) && T.Host.Current(Ticket) && T.StandingCurrent(A);
    }

    template<class StandType>
    void Compare(const StandType& S,AIsland& A,const TArray<FMatrix>& Frames)
    {
        int Verified=0;
        if (Current(S,A) && Frames.Num()==Plants.Num())
        {
            const auto Origin=A.GetActorTransform();
            for (int I=0;I<Plants.Num();++I)
            {
                auto& P=Plants[I];
                const auto& E=P.Entry;
                const auto& B=E.Plant;
                FTransform GT;
                if (!P.Resolve(A,false) || !P.Group->GetInstanceTransform(int32(E.Item),GT,true) ||
                    !GT.IsValid() || Frames[I].ContainsNaN()) break;
                const auto Measure=[&](const FMatrix& M)
                {
                    const auto V=[](FVector F)->Contact::Vector{return {F.X,F.Y,F.Z};};
                    return Contact::Readback{B.Id,B.Code,V(M.GetOrigin()*.01),V(M.GetScaledAxis(EAxis::X)),
                        V(M.GetScaledAxis(EAxis::Y)),V(M.GetScaledAxis(EAxis::Z))};
                };
                const auto Native=Measure(GT.GetRelativeTransform(Origin).ToMatrixWithScale());
                const auto Packed=Measure(Frames[I]*Origin.ToInverseMatrixWithScale());
                const auto Fit=W::DryContact(*A.ReadyValley(),B,E.Ground.Z,true);
                if (!Fit || *Fit!=E.Ground || !R::Detail::Aligned(E,Native) || !R::Detail::Aligned(E,Packed)) break;
                const auto& T=S.WoodTrial;
                double Gap=DBL_MAX;
                for (const auto& V:{Contact::Vector{B.X,B.Y,E.Ground.Z},Native.Pivot,Packed.Pivot})
                {
                    const auto D=SV::Margin(*T.Sites,*T.Storm,V[0],V[1],B.RadiusM+Contact::PairM);
                    if (!D || *D<=0.) { Gap=0.; break; }
                    Gap=FMath::Min(Gap,*D);
                }
                const auto Floor=A.ReadyCanopy()->At(*A.ReadyValley(),B.X,B.Y);
                const auto Water=Confluence::At(A,GT.GetLocation());
                if (!(Gap>0.) || !Floor || !(Floor->Sun>=0. && Floor->Sun<=1.) ||
                    Water.World!=S.World || Water.Body!=Confluence::EBody::Dry ||
                    FMath::Abs(Water.BedM-GT.GetLocation().Z*.01)>.001) break;
                UE_LOG(LogTemp,Display,TEXT("STORM_PLANT generation=%llu event=%llu id=%llu parent=%llu code=%u slot=%u item=%u row=%d distance_m=%.5f gap_mm=%.5f sun=%.6f wetness=%.6f"),
                    Ticket,uint64(T.Storm->Fallen.Id),uint64(B.Id),uint64(B.Parent),B.Code,E.Slot,E.Item,P.Slot.Row,
                    R::Distance(T.Storm->Fallen,B.X,B.Y),Gap*1000.,Floor->Sun,Water.Wetness);
                ++Verified;
            }
        }
        Complete=Verified>0 && Verified==Plants.Num() && Current(S,A);
        UE_LOG(LogTemp,Display,TEXT("STORM_PLANTS world=%s generation=%llu requested=%d received=%d verified=%d current=%d"),
            *S.World.ToString(),Ticket,Plants.Num(),Frames.Num(),Verified,int(Current(S,A)));
    }

    template<class StandType>
    void Start(const TSharedPtr<StandType>& S,AIsland& A)
    {
        if (Requested || !Current(*S,A)) return;
        TArray<CanopyReview::FSlot> Slots;
        for (auto& P:Plants)
        {
            if (!P.Resolve(A,true)) return;
            Slots.Add(P.Slot);
        }
        Requested=true;
        CanopyReview::Read(A.GetWorld()->Scene,MoveTemp(Slots),
            [Weak=TWeakPtr<StandType>(S),Generation=Ticket](TArray<FMatrix> Frames)
        {
            const auto Owner=Weak.Pin();
            if (Owner && Owner->Owner.IsValid() && Owner->RecoverySurvey.Ticket==Generation)
                Owner->RecoverySurvey.Compare(*Owner,*Owner->Owner.Get(),Frames);
        });
    }
};
}

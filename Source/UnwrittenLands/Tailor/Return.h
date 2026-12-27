#pragma once

#include "Sew.h"

namespace Tailor
{
// Optional extension for the existing world transaction. The profile alone
// never proves possession. Stock geometry and dye stay in the source receipt.
struct Tag
{
    Key World{}, Recipe{}, ProductMaterial{}, FabricMaterial{}, Revision{}, Lot{};
    Ref Made{}, Cloth{}, Dye{};
    Pattern Shape{};
    std::uint32_t Rgb{};
    Mount Hung{};
    bool operator==(const Tag&) const = default;
};
inline Tag Label(const Quote& Q,Ref Made)
{
    return {Q.World,Q.Recipe,Q.OutputMaterial,Q.Source.Cloth.Material,Q.Source.Cloth.Revision,
        Q.Style.Color.Lot,Made,Q.Source.Id,Q.Sachet,Q.Style.Shape,Q.Style.Color.Rgb,Q.Target};
}

inline bool Matches(const Tag& T,const Quote& Original,const Quartermaster::ItemHistory& H)
{
    using namespace Quartermaster;
    const auto L=Cut(T.Shape,Original.Source.Width,Original.Source.Length);
    return ValidItemHistory(H) && H.Kind==HistoryKind::Crafted && H.World==T.World &&
        H.Material==T.ProductMaterial && H.Context==T.Recipe && H.Count==2 &&
        T==Label(Original,{H.Item,H.History}) && H.Parents[0]==T.Cloth && H.Parents[1]==T.Dye &&
        L.Error==Problem::None && Original.Source.Cloth.Valid() && Original.Style.Color.Covers(L.Sewn) &&
        (T.Shape.Product==Use::Curtain ? T.Hung.Valid() : T.Hung==Mount{});
}

// Recover the exact rectangle from a complete authorized view of the
// transaction, including offcuts no longer in local custody. Re-check
// ownership via PickMembers before using it. This lookup never grants it.
inline std::optional<Piece> Offcut(const Tag& T,const Quote& Original,const Quartermaster::ItemHistory& Product,
    std::span<const Quartermaster::ItemHistory> Archive,Ref Wanted)
{
    using namespace Quartermaster;
    if (!Matches(T,Original,Product) || !ValidRef(Wanted) || Archive.size()>4096) return {};
    const auto Plan=Cut(T.Shape,Original.Source.Width,Original.Source.Length);
    std::array<const ItemHistory*,12> Sorted{};
    int Count=0;
    for (const auto& H:Archive)
    {
        if (H.World!=T.World || H.Kind!=HistoryKind::Crafted || H.Material!=T.FabricMaterial ||
            H.Parents[0]!=T.Cloth) continue;
        if (Count>=Plan.Returned || !ValidItemHistory(H) || H.Count!=1 || H.Context!=T.Recipe ||
            H.Sequence!=Product.Sequence || H.Actor!=Product.Actor || H.Place!=Product.Place ||
            H.Item==T.Made.Item || H.History==T.Made.History) return {};
        for (int I=0;I<Count;++I)
            if (Sorted[I]->Item==H.Item || Sorted[I]->History==H.History) return {};
        Sorted[Count++]=&H;
    }
    if (Count!=Plan.Returned) return {};
    std::sort(Sorted.begin(),Sorted.begin()+Count,[](auto* A,auto* B){ return A->Item<B->Item; });
    std::optional<Piece> Found;
    for (int I=0;I<Count;++I)
    {
        const auto& H=*Sorted[I];
        const auto& R=Plan.Offcuts[I];
        if (!(H.Facts.Known&KnownLength) || H.Facts.LengthMm!=Key(R.Length)) return {};
        if (Ref{H.Item,H.History}==Wanted) Found=Piece{Wanted,Original.Source.Cloth,R.Width,R.Length};
    }
    return Found;
}

using TagBytes=std::array<std::uint8_t,176>;
inline TagBytes Encode(const Tag& T)
{
    Quartermaster::RecordDetail::Writer<176> W;
    W.Put(1,1);
    for (auto V:{T.World,T.Recipe,T.ProductMaterial,T.FabricMaterial,T.Revision,T.Lot,
        T.Made.Item,T.Made.History,T.Cloth.Item,T.Cloth.History,T.Dye.Item,T.Dye.History}) W.Put(V);
    const auto& P=T.Shape;
    W.Put(Key(P.Product),1); W.Put(Key(P.Down),1);
    for (auto V:{P.Width,P.Length,P.Sleeve,P.Armhole,P.Allowance}) W.Put(V,4);
    W.Put(P.Pockets,1); W.Put(P.Lined,1); W.Put(T.Rgb,4);
    for (auto G:{T.Hung.Site,T.Hung.Window,T.Hung.Rod})
        for (auto V:{G.A,G.B,G.C,G.D}) W.Put(V,4);
    W.Put(T.Hung.ReverseFace,1);
    return W.Finish();
}

inline std::optional<Tag> Restore(std::span<const std::uint8_t> Bytes,Key World,
    const Quote& Original,const Quartermaster::ItemHistory& H,const Mount& Binding)
{
    if (Bytes.size()!=TagBytes{}.size()) return {};
    Quartermaster::RecordDetail::Reader R{Bytes};
    if (R.Get(1)!=1) return {};
    Tag T;
    for (auto* V:{&T.World,&T.Recipe,&T.ProductMaterial,&T.FabricMaterial,&T.Revision,&T.Lot,
        &T.Made.Item,&T.Made.History,&T.Cloth.Item,&T.Cloth.History,&T.Dye.Item,&T.Dye.History}) *V=R.Get();
    auto& P=T.Shape;
    P.Product=Use(R.Get(1)); P.Down=Grain(R.Get(1));
    for (auto* V:{&P.Width,&P.Length,&P.Sleeve,&P.Armhole,&P.Allowance})
    {
        const auto Value=R.Get(4);
        if (Value>5000) return {};
        *V=int(Value);
    }
    P.Pockets=R.Bit(); P.Lined=R.Bit(); T.Rgb=std::uint32_t(R.Get(4));
    for (auto* G:{&T.Hung.Site,&T.Hung.Window,&T.Hung.Rod})
        for (auto* V:{&G->A,&G->B,&G->C,&G->D}) *V=std::uint32_t(R.Get(4));
    T.Hung.ReverseFace=R.Bit();
    if (!R.Finish() || T.World!=World || T.Hung!=Binding || !Matches(T,Original,H)) return {};
    return T;
}

// Cold host path. Resolve the product by identity rather than archive
// position. The owner supplies its original receipt and authorized history
// closure, including each byproduct. Never re-cut to repair missing records.
inline std::optional<Tag> RecoverCut(std::span<const std::uint8_t> Bytes,Key World,Ref Product,
    const Quote& Original,std::span<const Quartermaster::ItemHistory> History,const Mount& Binding)
{
    using namespace Quartermaster;
    if (!World || History.size()>4096 || !ValidRef(Product)) return {};
    const auto Find=[&](Ref Id)->const ItemHistory*
    {
        for (const auto& H:History)
            if (H.World==World && H.Item==Id.Item && H.History==Id.History) return &H;
        return nullptr;
    };
    const auto* H=Find(Product);
    const auto* S=Find(Original.Source.Id);
    const auto* D=Find(Original.Sachet);
    if (!H || !S || !D || S->Material!=Original.Source.Cloth.Material ||
        D->Material!=Original.Style.Color.Material || S->Material==D->Material ||
        TraceOrigins(*H,History,true).Status!=HistoryStatus::Complete) return {};
    const auto T=Restore(Bytes,World,Original,*H,Binding);
    if (!T) return {};
    const auto Plan=Cut(T->Shape,Original.Source.Width,Original.Source.Length);
    int Count=0;
    Ref First{};
    for (const auto& Event:History)
    {
        if (Event.World!=World || Event.Kind!=HistoryKind::Crafted || &Event==H) continue;
        if (!ValidItemHistory(Event) || Event.Item==Product.Item) return {};
        for (std::size_t I=0; I<Event.Count; ++I)
        {
            const Ref Parent=Event.Parents[I];
            if (Parent.Item==T->Dye.Item) return {};
            if (Parent.Item!=T->Cloth.Item) continue;
            if (Parent!=T->Cloth || Event.Material!=T->FabricMaterial || ++Count>Plan.Returned) return {};
            First={Event.Item,Event.History};
        }
    }
    // Offcut validates the entire sorted set, including the matching cut,
    // sequence, source, length, actor and uniqueness, in a single lookup.
    if (Count!=Plan.Returned || (Count && !Offcut(*T,Original,*H,History,First))) return {};
    return T;
}

struct Drape
{
    Rod Rail;
    Pattern Shape;
    bool ReverseFace;
    double DeflectionCm;

    // Evaluate on the current FHomePiece, in island-local cm. The pleats
    // and breeze are visual only. Never move the rod or write to the room.
    template<class HomePiece>
    auto Point(const HomePiece& Window,double U,double V) const
    {
        const double Fullness=(Shape.Width-Rail.SpanMm)/10.;
        const double Fold=std::min(3.,Fullness/20.)*std::sin(12.*3.141592653589793*U);
        return Window.Point(Rail.OutCm+Fold+DeflectionCm*V*V,
            Rail.CenterCm+(U-.5)*Rail.SpanMm/10.,Rail.HeightCm-V*Shape.Length/10.);
    }
};

// Links is the room's Hearth::Links<FGuid>, Ledger is FHomeLedger. Never
// persist a transform. Read access (including rejoin visibility) is external.
template<class Links,class Ledger,class Kind>
std::optional<Drape> Hang(const Tag& T,const Links& Room,const Ledger& Home,Kind WindowKind,
    const Rod& R,bool Visible,std::optional<double> LocalBreezeMps,bool ReducedMotion)
{
    if (!Visible || !Quartermaster::ValidRef(T.Made) || !Room.Valid() || Room.World!=Home.World || Home.Serial<=0 ||
        Words(Room.Site)!=T.Hung.Site || Words(Room.Window)!=T.Hung.Window ||
        Measure(T.Shape,T.Hung,R)!=Problem::None) return {};
    const auto* W=Home.Find(Room.Window);
    if (!W || W->Kind!=WindowKind || W->Turn>=24 || !W->Builder.IsValid() ||
        !std::isfinite(W->At.X) || !std::isfinite(W->At.Y) || !std::isfinite(W->At.Z)) return {};
    if (LocalBreezeMps && !std::isfinite(*LocalBreezeMps)) return {};
    const double Swing=ReducedMotion ? 0. : std::clamp(LocalBreezeMps.value_or(0.)*1.4,-10.,10.);
    return Drape{R,T.Shape,T.Hung.ReverseFace,Swing};
}
}

#pragma once

#include "Sew.h"

namespace Tailor
{
// Store all four words of a Homestead identifier. No truncation or reliance
// on spawn order. Site and bracket identities belong to Hearth and Architect.
struct Id
{
    std::uint32_t A{},B{},C{},D{};
    bool operator==(const Id&) const = default;
};
template<class Guid> Id Words(const Guid& G) { return {G.A,G.B,G.C,G.D}; }

struct Mount
{
    Id Site{}, Window{}, Rod{};
    bool ReverseFace=false;
    bool operator==(const Mount&) const = default;
    bool Valid() const
    {
        return Site!=Id{} && Window!=Id{} && Rod!=Id{} && Site!=Window && Rod!=Window && Rod!=Site;
    }
};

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
inline Tag Label(const Quote& Q,Ref Made,Mount M={})
{
    return {Q.World,Q.Recipe,Q.OutputMaterial,Q.Source.Cloth.Material,Q.Source.Cloth.Revision,
        Q.Style.Color.Lot,Made,Q.Source.Id,Q.Sachet,Q.Style.Shape,Q.Style.Color.Rgb,M};
}

inline bool Matches(const Tag& T,const Quote& Original,const Quartermaster::ItemHistory& H)
{
    using namespace Quartermaster;
    const auto L=Cut(T.Shape,Original.Source.Width,Original.Source.Length);
    return ValidItemHistory(H) && H.Kind==HistoryKind::Crafted && H.World==T.World &&
        H.Material==T.ProductMaterial && H.Context==T.Recipe && H.Count==2 &&
        T==Label(Original,{H.Item,H.History},T.Hung) && H.Parents[0]==T.Cloth && H.Parents[1]==T.Dye &&
        L.Error==Problem::None && Original.Source.Cloth.Valid() && Original.Style.Color.Covers(L.Sewn) &&
        (T.Shape.Product==Use::Curtain ? T.Hung.Valid() : T.Hung==Mount{});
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

// The room owner supplies this measured bracket in the current window's
// local frame, after access, support, shutter and daylight checks.
struct Rod
{
    Id Anchor{};
    int SpanMm{}, FreeDropMm{};
    double OutCm{}, CenterCm{}, HeightCm{};
};

inline Problem Measure(const Pattern& P,const Mount& M,const Rod& R)
{
    if (P.Product!=Use::Curtain || !M.Valid() || R.Anchor!=M.Rod ||
        R.SpanMm<=0 || R.SpanMm>5000 || R.FreeDropMm<=0 ||
        !std::isfinite(R.OutCm) || !std::isfinite(R.CenterCm) || !std::isfinite(R.HeightCm) ||
        P.Width<R.SpanMm || P.Width>2*R.SpanMm || P.Length>R.FreeDropMm ||
        Cut(P,10000,100000).Error!=Problem::None) return Problem::Mount;
    return Problem::None;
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
    if (!Visible || !Room.Valid() || Room.World!=Home.World || Home.Serial<=0 ||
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

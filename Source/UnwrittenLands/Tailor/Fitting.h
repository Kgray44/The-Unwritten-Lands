#pragma once

#include "Textile.h"
#include "../Identity/CreatorDraft.h"
#include "../Character/ExplorerDrape.h"

namespace Tailor
{
enum class Depth { Simple, Construction, PatternDesign };
enum class Action { Compare, DepthNext, Pockets, Lining, Longer, Shorter, Undo, Dye, Cancel, Confirm };
struct Design
{
    Pattern Shape{};
    Bath Color{};
    bool operator==(const Design&) const = default;
};

// Borrow the active Creator's Draft, never save or spend from an inspection.
// Wayfinder maps keys, pad or pointer events to actions. Cancel removes this
// overlay, leaving earlier edits in the enclosing fitting intact.
struct TryOn
{
    Design Choice{};
    std::optional<Design> Undo{};
    Depth Page=Depth::Simple;
    bool Original=false, Open=true;

    bool Change(Action A,const Bath& Swatch={})
    {
        if (!Open) return false;
        Design Next=Choice;
        switch (A)
        {
        case Action::Cancel: Open=false; Original=true; Undo.reset(); return true;
        case Action::Compare: Original=!Original; return true;
        case Action::DepthNext: Page=Depth((int(Page)+1)%3); return true;
        case Action::Undo:
            if (!Undo) return false;
            Choice=*Undo; Undo.reset(); Original=false; return true;
        case Action::Dye: if (!Swatch.Covers(1)) return false; Next.Color=Swatch; break;
        case Action::Pockets: Next.Shape.Pockets=!Next.Shape.Pockets; break;
        case Action::Lining: Next.Shape.Lined=!Next.Shape.Lined; break;
        case Action::Longer: case Action::Shorter:
            if (Next.Shape.Length<200 || Next.Shape.Length>5000) return false;
            Next.Shape.Length+=A==Action::Longer ? 20 : -20;
            break;
        default: return false; // confirmation requires a fresh owner transaction
        }
        if (Next==Choice || Cut(Next.Shape,10000,100000).Error!=Problem::None) return false;
        Undo=Choice; Choice=Next; Original=false;
        return true;
    }
};

struct Body
{
    int ChestMm{}, TorsoMm{}, ReachMm{}, UpperArmMm{};
    // Measured at the current pose. Includes seated hip clearance and turn.
    int ChestExpansionMm{}, FreeDropMm{};
};
enum class Advice { Ready, TryRidge, MissingContact, MoreEase, ShorterHem, DifferentSleeve, RollCape, OuterStrap, StowPack, FoldWing, OriginalStrap };

// Kestrel::Mechanical::Webbing emits 28 shoulder and 32 leg segments
// per side. Each segment has four double-sided quads of 12 vertices.
// Keep the four corners at each station from board to shoulder crown.
// These are transient fit samples in Embodiment's shoulder frame, cm.
struct ShoulderBands
{
    using Section=std::array<ExplorerDrape::Point,4>;
    std::array<std::array<Section,9>,2> Side{};
};

template<class PointAt>
inline std::optional<ShoulderBands> SampleHarness(std::size_t Count,PointAt Read)
{
    constexpr std::size_t PerSide=(28+32)*48;
    if (Count!=2*PerSide) return {};
    ShoulderBands Bands;
    for (std::size_t S=0; S<2; ++S)
    {
        auto& Run=Bands.Side[S];
        for (std::size_t I=0; I<Run.size(); ++I)
        {
            // Last station uses vertex B of the preceding segment's ABC.
            const auto Start=S*PerSide+(I==8 ? 7*48+1 : I*48);
            for (std::size_t J=0; J<4; ++J)
            {
                const auto V=Read(Start+12*J);
                if (!std::isfinite(V.Square()) || V.Square()>40000.f || (S ? V.y<=0 : V.y>=0))
                    return {};
                Run[I][J]=V;
            }
        }
    }
    return Bands;
}

inline bool ClearsShirt(const ExplorerDrape::Tunic& Shirt,const ShoulderBands& Bands,float Padding)
{
    using namespace ExplorerDrape;
    auto Clear=[&](Point V)
    {
        if (!std::isfinite(V.Square())) return false;
        const float U=V.y/Tunic::Spacing+Tunic::Across/2;
        if (U<0 || U>=Tunic::Across-1) return false;
        // Outward alone returns zero for an unmeasured slice.
        const int I=int(U);
        if (Shirt.Slices[I].Extent[6]==-Tunic::Empty &&
            Shirt.Slices[I+1].Extent[6]==-Tunic::Empty) return false;
        return Shirt.Outward(V.x,V.y,V.z,0.f,1.f,Padding)==0.f;
    };
    for (const auto& Run:Bands.Side)
        for (const auto& Section:Run)
        {
            for (const auto& V:Section) if (!Clear(V)) return false;
            // A raised seam can fit between both edges of the inner face.
            if (!Clear((Section[2]+Section[3])*.5f)) return false;
        }
    return true;
}

struct GearContact
{
    const ExplorerDrape::Tunic* Shirt{};
    std::array<ExplorerDrape::Sleeve,4> Arms{};
    // Current and alternative points in the same yawing shoulder frame, cm.
    ExplorerDrape::Point Strap{}, Outer{};
    bool Glider=false, OuterApproved=false, UsingOuter=false, CapeRolled=false;
    // Kestrel supplies the result of its own sweep for each route.
    bool WingClear=false, OuterWingClear=false;
    std::optional<ShoulderBands> Harness{}, OuterHarness{};
};

inline Advice CheckFit(const Pattern& P,const Fabric& F,const Body& B,
    const Identity::V1::FIds& Look,const GearContact& Gear)
{
    using namespace ExplorerDrape;
    if (!Identity::V1::Pack(Look) || !F.Valid() || P.Product!=Use::Jacket ||
        Cut(P,10000,100000).Error!=Problem::None ||
        B.ChestMm<400 || B.ChestMm>2000 || B.TorsoMm<=0 || B.ReachMm<=0 || B.ReachMm>1500 ||
        B.UpperArmMm<=0 || B.UpperArmMm>1000 || B.ChestExpansionMm<0 || B.ChestExpansionMm>400 ||
        B.FreeDropMm<=0) return Advice::MissingContact;
    if (!(Identity::V1::Coverage(Look)&1)) return Advice::TryRidge;
    const int Layers=P.Lined ? 2 : 1;
    const int Bulk=(7*Layers*F.ThicknessMicrons+999)/1000;
    if (P.Width*2<B.ChestMm+B.ChestExpansionMm+60+Bulk || P.Length<B.TorsoMm) return Advice::MoreEase;
    if (P.Length>B.FreeDropMm) return Advice::ShorterHem;
    if (std::abs(P.Sleeve-B.ReachMm)>60 || 2*P.Armhole<B.UpperArmMm+40+Bulk)
        return Advice::DifferentSleeve;
    const bool Pack=Look[Identity::TrailPack]!=0;
    if (!Pack && !Gear.Glider) return Advice::Ready;
    if ((Identity::V1::Coverage(Look)&4) && !Gear.CapeRolled) return Advice::RollCape;
    if (!Gear.Shirt || !Gear.Shirt->Count) return Advice::MissingContact;
    const float Padding=.6f+float(Layers*F.ThicknessMicrons)/10000.f;
    auto Clear=[&](Point Pos)
    {
        if (!std::isfinite(Pos.Square()) || Pos.Square()>40000.f) return false;
        const float Back=Gear.Shirt->Behind(Pos.y,Pos.z,Padding);
        if (!std::isfinite(Back) || Back>=Tunic::Empty-Padding || Pos.x>Back) return false;
        for (const auto& Arm:Gear.Arms)
            if (!(Arm.Radius>0.f && Pos.x+Padding<=Arm.Clearance(Pos,Tunic::Empty))) return false;
        return true;
    };
    auto Route=[&](bool Outer)
    {
        if ((Outer && !Gear.OuterApproved) || !Clear(Outer ? Gear.Outer : Gear.Strap))
            return Pack ? Advice::StowPack : Advice::FoldWing;
        if (!Gear.Glider) return Advice::Ready;
        if (!(Outer ? Gear.OuterWingClear : Gear.WingClear)) return Advice::FoldWing;
        const auto& Bands=Outer ? Gear.OuterHarness : Gear.Harness;
        if (!Bands) return Advice::MissingContact;
        return ClearsShirt(*Gear.Shirt,*Bands,Padding) ? Advice::Ready : Advice::FoldWing;
    };
    const auto Selected=Route(Gear.UsingOuter);
    if (Selected==Advice::Ready || Route(!Gear.UsingOuter)!=Advice::Ready) return Selected;
    return Gear.UsingOuter ? Advice::OriginalStrap : Advice::OuterStrap;
}
}

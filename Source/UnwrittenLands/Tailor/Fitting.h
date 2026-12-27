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
enum class Advice { Ready, TryRidge, MissingContact, MoreEase, ShorterHem, DifferentSleeve, RollCape, OuterStrap, StowPack, FoldWing };

struct GearContact
{
    const ExplorerDrape::Tunic* Shirt{};
    std::array<ExplorerDrape::Sleeve,4> Arms{};
    // Current and alternative points in the same yawing shoulder frame, cm.
    ExplorerDrape::Point Strap{}, Outer{};
    bool Glider=false, OuterApproved=false, UsingOuter=false, CapeRolled=false;
    // Kestrel supplies the result of its own sweep for each route.
    bool WingClear=false, OuterWingClear=false;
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
    const bool Outer=Gear.OuterApproved && (!Gear.Glider || Gear.OuterWingClear) && Clear(Gear.Outer);
    const auto Fallback=Gear.Glider && !Pack ? Advice::FoldWing : Advice::StowPack;
    if (Gear.UsingOuter) return Outer ? Advice::Ready : Fallback;
    if ((!Gear.Glider || Gear.WingClear) && Clear(Gear.Strap)) return Advice::Ready;
    return Outer ? Advice::OuterStrap : Fallback;
}
}

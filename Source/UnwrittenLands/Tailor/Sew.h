#pragma once

#include "Fitting.h"
#include "../Artisan/IndividualRecipe.h"

namespace Tailor
{
using Ref=Quartermaster::ItemRef;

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

// The room owner supplies this measured bracket in the current window's
// local frame, after access, support, shutter and daylight checks.
struct Rod
{
    Id Anchor{};
    int SpanMm{}, FreeDropMm{};
    double OutCm{}, CenterCm{}, HeightCm{};
    bool operator==(const Rod&) const = default;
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

struct Piece
{
    Ref Id{};
    Fabric Cloth{};
    int Width{}, Length{};
    bool operator==(const Piece&) const = default;
};

// Immutable quote. The server resolves both members and their properties
// again from the local bench. No client-selected ids for newly made things.
struct Quote
{
    Design Style{};
    Piece Source{};
    Ref Sachet{};
    Key World{}, BoltStack{}, BoltRevision{}, DyeStack{}, DyeRevision{}, Recipe{}, OutputMaterial{};
    Mount Target{};
    Rod Measured{};
    Key SupportRevision{};
    bool operator==(const Quote&) const = default;
};

struct Bench
{
    const Quartermaster::MemberStack& Stock;
    const Quartermaster::MemberStack& Dyes;
    std::span<const Quartermaster::ItemHistory> Archive;
    Artisan::CraftStackAccess Access;
    Artisan::CraftIdentity Make;
    std::span<const Ref> NewScraps;
    bool CanUseCloth=false, CanUseDye=false;
};

struct Result
{
    Layout Pieces;
    Artisan::IndividualRecipePlan Craft; // remaining stacks in cloth, dye order
    std::array<Quartermaster::ItemHistory,12> Scraps{};
    Key DryUg{}, OffcutUg{}, WasteUg{}, BoundUg{}, SpentBathUg{};

    Fabric StockCloth{};
    Piece Remnant(int I) const
    {
        if (I<0 || I>=Pieces.Returned) return {};
        const auto& H=Scraps[I];
        const auto& R=Pieces.Offcuts[I];
        return {{H.Item,H.History},StockCloth,R.Width,R.Length};
    }
};

// One invocation of the owner's compare-and-commit, including the whole
// craft, loss, byproducts, binding and updated stacks. Commit must recheck
// revisions atomically and never retain borrowed references. No local ledger.
template<class Transaction>
Problem Confirm(const Quote& Seen,const Quote& Fresh,const Bench& B,Problem Compatibility,Transaction&& Commit)
{
    using namespace Quartermaster;
    if (Seen!=Fresh || Fresh.World!=B.Make.World ||
        Fresh.BoltStack!=B.Stock.Id || Fresh.BoltRevision!=B.Stock.Revision ||
        Fresh.DyeStack!=B.Dyes.Id || Fresh.DyeRevision!=B.Dyes.Revision) return Problem::Changed;
    if (Compatibility!=Problem::None) return Compatibility;
    if (!B.CanUseCloth || !B.CanUseDye) return Problem::Access;
    if (Fresh.Style.Shape.Product==Use::Curtain)
    {
        if (!Fresh.SupportRevision || Measure(Fresh.Style.Shape,Fresh.Target,Fresh.Measured)!=Problem::None)
            return Problem::Mount;
    }
    else if (Fresh.Target!=Mount{} || Fresh.Measured!=Rod{} || Fresh.SupportRevision) return Problem::Mount;
    const Piece& S=Fresh.Source;
    const auto& Dye=Fresh.Style.Color;
    if (!S.Cloth.Valid() || S.Cloth.Material!=B.Stock.Material ||
        Dye.Material!=B.Dyes.Material || B.Stock.Material==B.Dyes.Material ||
        Fresh.OutputMaterial==B.Stock.Material || Fresh.OutputMaterial==B.Dyes.Material ||
        !Fresh.Recipe || !Fresh.OutputMaterial || B.Stock.Id==B.Dyes.Id) return Problem::Stock;
    const auto L=Cut(Fresh.Style.Shape,S.Width,S.Length);
    if (L.Error!=Problem::None) return L.Error;
    if (!Dye.Covers(L.Sewn)) return Problem::Dye;
    if (B.NewScraps.size()!=std::size_t(L.Returned) || B.Stock.Count>MaxStackMembers ||
        B.NewScraps.size()+B.Stock.Count>MaxStackMembers+1) return Problem::Stock;
    const auto Cloth=PickMembers(B.Stock,{&S.Id.Item,1},B.CanUseCloth);
    const auto Dose=PickMembers(B.Dyes,{&Fresh.Sachet.Item,1},B.CanUseDye);
    if (!Cloth.Count || !Dose.Count || Cloth.Items[0]!=S.Id || Dose.Items[0]!=Fresh.Sachet)
        return Problem::Access;
    // A stale restored stack may still list a previously cut member. Reject
    // that inconsistency even if its stack revision and local grants match.
    if (B.Archive.size()>4096) return Problem::Stock;
    for (const auto& H:B.Archive)
    {
        if (H.World!=Fresh.World || H.Kind!=HistoryKind::Crafted) continue;
        if (!ValidItemHistory(H)) return Problem::Stock;
        for (std::size_t I=0;I<H.Count;++I)
            if (H.Parents[I].Item==S.Id.Item || H.Parents[I].Item==Fresh.Sachet.Item)
                return Problem::Changed;
    }
    const Artisan::RecipeSpec Recipe{Fresh.World,Fresh.Recipe,Fresh.OutputMaterial,2,
        {{{S.Cloth.Material,1},{Dye.Material,1}}}};
    const std::array Inputs{Artisan::CraftStackInput{&B.Stock,Cloth,B.CanUseCloth},
                            Artisan::CraftStackInput{&B.Dyes,Dose,B.CanUseDye}};
    Result R{L,Artisan::PlanIndividualRecipe(Recipe,B.Make,Inputs,B.Archive,B.Access)};
    if (R.Craft.Status!=PackResult::Ready) return Problem::Access;

    const auto Free=[&](Ref Id)
    {
        if (!ValidRef(Id) || Id.Item==B.Stock.Id || Id.Item==B.Dyes.Id) return false;
        for (const auto* Stack:{&B.Stock,&B.Dyes})
            for (std::size_t I=0; I<Stack->Count; ++I)
            {
                const auto M=Stack->Members[I].Ref;
                if (M.Item==Id.Item || M.History==Id.History) return false;
            }
        for (const auto& Record:B.Archive)
            if (Record.World==Fresh.World && (Record.Item==Id.Item || Record.History==Id.History)) return false;
        return true;
    };
    if (!Free({B.Make.Item,B.Make.History})) return Problem::Stock;
    // Canonical ordinal for recovery independent of archive or stack order.
    std::array<Ref,12> Ordered{};
    std::copy(B.NewScraps.begin(),B.NewScraps.end(),Ordered.begin());
    std::sort(Ordered.begin(),Ordered.begin()+L.Returned,[](Ref Left,Ref Right){ return Left.Item<Right.Item; });
    for (std::size_t I=0; I<B.NewScraps.size(); ++I)
    {
        const auto Id=Ordered[I];
        if (!Free(Id) || Id.Item==B.Make.Item || Id.History==B.Make.History) return Problem::Stock;
        for (auto Earlier:std::span<const Ref>(Ordered).first(I))
            if (Earlier.Item==Id.Item || Earlier.History==Id.History) return Problem::Stock;
        auto& H=R.Scraps[I];
        H=MakeCraftHistory(Fresh.World,Id.History,Id.Item,S.Cloth.Material,B.Make.Sequence,
            B.Make.Place,B.Make.Actor,Cloth,true);
        H.Context=Fresh.Recipe;
        H.Facts={KnownLength,0,Key(L.Offcuts[I].Length)};
        if (!ValidItemHistory(H)) return Problem::Stock;
    }
    // Return byproducts to the input stack in this same revision. The
    // original member is already absent, even if every offcut is retained.
    auto& Remaining=R.Craft.Remaining[0];
    for (const auto& Scrap:B.NewScraps) Remaining.Members[Remaining.Count++]={Scrap};
    std::sort(Remaining.Members.begin(),Remaining.Members.begin()+Remaining.Count,
        [](const StackMember& A,const StackMember& Other){ return A.Ref.Item<Other.Ref.Item; });
    if (!ValidMemberStack(Remaining)) return Problem::Stock;
    R.StockCloth=S.Cloth;
    R.DryUg=L.Sewn*S.Cloth.Gsm;
    R.OffcutUg=L.Usable*S.Cloth.Gsm;
    R.WasteUg=L.Waste*S.Cloth.Gsm;
    R.BoundUg=Dye.BoundUg();
    R.SpentBathUg=Dye.SolidsUg-R.BoundUg;
    if (R.DryUg+R.OffcutUg+R.WasteUg!=Key(S.Width)*S.Length*S.Cloth.Gsm) return Problem::Stock;
    return Commit(Fresh,R) ? Problem::None : Problem::Changed;
}
}

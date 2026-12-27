#pragma once

#include "Sew.h"
#include "../UI/WayfinderII/FittingFocus.h"

namespace Tailor
{
// Index only for Wayfinder's int-valued focus key. Never narrow a dye lot
// or look it up by a grid position. Keep one mapping for this SFitting.
struct SwatchKeys
{
    std::array<Key,32> Lots{};
    int Used=0;
    std::optional<WayfinderII::FitKey> Resolve(Action A,Key Lot=0)
    {
        int Index=int(A);
        if (A==Action::Dye)
        {
            if (!Lot) return {};
            int I=0;
            while (I<Used && Lots[I]!=Lot) ++I;
            if (I==int(Lots.size())) return {};
            if (I==Used) Lots[Used++]=Lot;
            Index=int(Action::Confirm)+1+I;
        }
        // SFitting reserves Count and Count+1 for presets and outfits.
        return WayfinderII::FitKey{WayfinderII::FitControl::Variant,Index,Identity::Count+2};
    }
};

// Use the owning controller's live binding, including after remaps.
// The parent still decides which user and control has focus.
template<class Controller,class Input>
bool ComparePressed(const Controller& Player,Input Logical,Input Physical,bool HasFocus,bool Repeat)
{
    return HasFocus && !Repeat && Player.BoundKey(Logical)==Physical;
}

inline bool CanCut(const TryOn& Draft,const Piece& Stock,Advice Fit,bool Presented)
{
    if (!Draft.Open || Draft.Original || !Presented || Fit!=Advice::Ready ||
        !Quartermaster::ValidRef(Stock.Id) || !Stock.Cloth.Valid()) return false;
    const auto L=Cut(Draft.Choice.Shape,Stock.Width,Stock.Length);
    return L.Error==Problem::None && Draft.Choice.Color.Covers(L.Sewn);
}

// One activation for both SFitting buttons and remapped input. Present
// revalidates the live target even on confirmation. Close only on receipt.
// No retained claim on stock between input events.
template<class Preview,class Submit>
Problem Activate(TryOn& Draft,Action A,const Bath& Color,const Quote& Seen,Advice Fit,
    Key LayoutVersion,Key Painted,bool Repeated,Preview&& Present,Submit&& CutOnce)
{
    if (Repeated || !WayfinderII::FitActionCurrent(!Draft.Open,LayoutVersion,Painted))
        return Problem::Changed;
    if (A==Action::Confirm)
    {
        if (Draft.Choice!=Seen.Style || !CanCut(Draft,Seen.Source,Fit,true)) return Problem::Fit;
        if (!Present(Draft)) return Problem::Fit;
        const auto Status=CutOnce(Seen);
        if (Status!=Problem::None) return Status;
        Draft.Change(Action::Cancel);
        Present(Draft);
        return Problem::None;
    }
    auto Next=Draft;
    if (!Next.Change(A,Color)) return Problem::Changed;
    if (!Present(Next) && A!=Action::Cancel)
    {
        Present(Draft);
        return Problem::Fit;
    }
    Draft=Next;
    return Problem::None;
}
}

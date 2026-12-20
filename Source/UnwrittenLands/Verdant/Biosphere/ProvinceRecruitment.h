#pragma once
#include "ProvinceLower.h"
#include "../Relics/ProvinceGrants.h"

// Join two existing read-only owners, never make an event or infer a
// permit from the presence of a log. This arm keeps full adult sweeps.
// Use the same frozen event receipt for the entire family and its herbs.
namespace Verdant::Biosphere::ForestTiles::Recruitment
{
namespace Events=Relics::Province::Granted;
namespace U=Thickets;
namespace L=Lower;
inline constexpr unsigned Revision=1;

template<class Fixed,class Reader,class CurrentEvents>
struct Rights
{
    Events::Stamp Stamp;
    const Fixed& Masks;
    const Reader& Read;
    const CurrentEvents& Sealed;

    // Sealed confirms the complete, consistent non-overlapping event
    // manifest and generation. Query the owner's active epoch again on
    // exit. Missing or retired neighbours invalidate the whole result.
    bool Current(const U::Key& k) const
    {
        return k.Valid() && k.Forest==Stamp.Forest && k.Events==Stamp.Events &&
            Masks.Current(k)==true && Sealed(Stamp)==true;
    }
    bool Current(const L::Key& k) const
    {
        return k.Valid() && Current(k.Upper) && Masks.Current(k)==true;
    }

    std::optional<bool> Bands(const U::Key& k,const Row&,const Arbor::CrownBands::Profile&) const
    {
        if (!Current(k)) return {};
        return false;
    }
    template<class Key>
    std::optional<double> Nurse(const Key& k,double x,double y) const
    {
        if (!Current(k)) return {};
        const auto v=Events::Nurse(Stamp,x,y,Read,Sealed);
        if (!v || !(*v>=0. && *v<=1.) || !Current(k)) return {};
        return *v;
    }
    template<class Key>
    std::optional<bool> Clear(const Key& k,const U::Shoot& q) const
    {
        if (!Current(k) || !(q.RootM>0. && q.SweepM>=q.RootM && q.HighM>q.LowM &&
            q.HoldM()<=Relics::Province::Reach && q.Tree.Z>=q.LowM && q.Tree.Z<=q.HighM)) return {};
        // Both predicates must be known even when one is a veto. Never
        // bypass an unready physical, water, lane or structure owner.
        const std::optional<bool> host=Masks.Clear(k,q);
        const auto space=Events::Block::Clear(Stamp,q.Tree.X,q.Tree.Y,q.HoldM(),Read,Sealed);
        if (!host || !space || !Current(k)) return {};
        return *host && *space;
    }
};
}

#pragma once
#include "Verdant/Ecoregions/Pinch.h"

namespace Living::CanopyWalk
{
// Independent short visual comparisons on the original signed decks.
// All ordinals are in forward order, including during the reverse walk.
namespace T=Verdant::Ecoregions::Traverse;
struct Slice
{
    unsigned Arm;
    std::uint32_t Digest;
    T::Survey Area;
    T::Bypass Side;
    unsigned First;
    int X,Y;
    std::string_view Moves;
    std::array<unsigned,T::Stops> Stations;
};
inline constexpr Slice Routes[]={
    {1,0x845b1ddbu,T::Survey::Holdout,T::Bypass::None,0,80,-80,"SWSWWNNN",{0,2,4,6,8}},
    {2,0x845b1ddbu,T::Survey::Holdout,T::Bypass::None,11,56,-76,"SSSS",{0,1,2,3,4}},
    {3,0x845b1ddbu,T::Survey::Primary,T::Bypass::None,19,-4,-12,"EEEEEESS",{0,2,4,6,8}},
    {4,0x845b1ddbu,T::Survey::Primary,T::Bypass::Shelf,47,32,0,"NNEENNENE",{0,1,3,5,9}},
    {5,0x845b1ddbu,T::Survey::Holdout,T::Bypass::None,94,-16,-248,"SSSESENNWN",{0,2,5,8,10}},
    {5,0x996ef6ceu,T::Survey::Holdout,T::Bypass::None,4,-12,-68,"EEENWNEEES",{0,2,4,7,10}},
    {5,0xcdc194a5u,T::Survey::Primary,T::Bypass::None,19,-108,20,"WWWSWNNN",{0,2,4,6,8}}
};
inline const Slice* Find(unsigned Arm,std::uint32_t Digest)
{
    for (const auto& S:Routes) if (Arm==S.Arm && Digest==S.Digest) return &S;
    return nullptr;
}

// Select only from the complete, fresh result of Replay or Pinch. No
// stitching, obstacle exceptions, wayfinding or synthetic ground heights.
inline bool Select(const Slice& S,const T::V::World& W,const T::Trees& Trees,T::Route& R)
{
    if (&S!=Find(S.Arm,W.Digest) || !T::Signed(W,Trees) || R.Digest!=S.Digest ||
        R.Parents!=Trees.Snapshot() || R.Area!=S.Area || S.First+S.Moves.size()>=R.Path.size() ||
        S.Stations.front()!=0 || S.Stations.back()!=S.Moves.size()) return false;
    for (unsigned I=1;I<T::Stops;++I)
        if (S.Stations[I]<=S.Stations[I-1]) return false;
    int X=S.X,Y=S.Y;
    for (unsigned I=0;I<=S.Moves.size();++I)
    {
        const auto& P=R.Path[S.First+I];
        const auto Site=W.At(X,Y);
        if (!Site || !Verdant::Ecoregions::Detail::ValidSite(*Site) || P.X!=X || P.Y!=Y ||
            P.GroundM!=Site->ElevationM) return false;
        if (I==S.Moves.size()) break;
        const char M=S.Moves[I];
        X+=4*((M=='E')-(M=='W'));
        Y+=4*((M=='N')-(M=='S'));
    }
    R.Path.erase(R.Path.begin()+S.First+S.Moves.size()+1,R.Path.end());
    R.Path.erase(R.Path.begin(),R.Path.begin()+S.First);
    R.Stations=S.Stations;
    return true;
}
}

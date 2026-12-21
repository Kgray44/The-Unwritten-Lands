#pragma once
#include "Verdant/Ecoregions/Pinch.h"
#include "Verdant/Terra/Woodland.h"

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
    {7,0x845b1ddbu,T::Survey::Holdout,T::Bypass::None,0,-312,-232,"ENNE",{0,1,2,3,4}},
    {6,0x845b1ddbu,T::Survey::Holdout,T::Bypass::None,0,-320,-232,"EEEEEE",{0,1,2,3,6}},
    {5,0x996ef6ceu,T::Survey::Holdout,T::Bypass::None,4,-12,-68,"EEENWNEEES",{0,2,4,7,10}},
    {5,0xcdc194a5u,T::Survey::Primary,T::Bypass::None,19,-108,20,"WWWSWNNN",{0,2,4,6,8}}
};
inline const Slice* Find(unsigned Arm,std::uint32_t Digest)
{
    for (const auto& S:Routes) if (Arm==S.Arm && Digest==S.Digest) return &S;
    return nullptr;
}

// Independent of both V15 routes, selected by the mature fraction of
// registered roots before any capture. Check the signed heights, swept
// trunks and full support, then require the same bidirectional live probes.
inline std::optional<T::Route> West(const T::V::World& W,const T::Trees& Trees,unsigned Arm)
{
    if (Arm!=6 && Arm!=7) return {};
    const auto* S=Find(Arm,W.Digest);
    if (!S || !T::Signed(W,Trees) || Trees.Count()!=8922) return {};
    // Keep the failed straight walk through boulder 414 as a negative.
    constexpr int BedCm[2][7]={{1012,1116,1227,1332,1436,1548,1621},{1227,1332,1317,1348,1438}};
    if (S->Moves.size()!=(Arm==6 ? 6u : 4u)) return {};
    constexpr double Radius=.4401;
    std::vector<unsigned> Blocked(T::V::Count);
    T::Search::MaskTrunks(Trees,Radius,Blocked);
    T::Route R{W.Digest,Trees.Snapshot(),S->Area,{},S->Stations};
    int X=S->X,Y=S->Y;
    for (unsigned I=0;I<=S->Moves.size();++I)
    {
        const int K=T::V::Index(128+X/4,128+Y/4);
        const auto Site=W.At(X,Y);
        if (!T::Search::Inside(K,S->Area) || !Site || !Verdant::Ecoregions::Detail::ValidSite(*Site) ||
            std::abs(Site->ElevationM*100.-BedCm[Arm-6][I])>.001 || Site->ChannelM<13. || Site->CoastM<5.) return {};
        R.Path.push_back({X,Y,Site->ElevationM});
        if (I==S->Moves.size()) break;
        const int DX=int(S->Moves[I]=='E'),DY=int(S->Moves[I]=='N');
        if (DX+DY!=1 || (Blocked[K]&(DX ? 1u : 2u))) return {};
        for (int J=0;J<=16;++J)
        {
            const auto Pad=::Terra::Woodland::Footprint(W,X+.25*J*DX,Y+.25*J*DY,std::hypot(.125,Radius)+1.e-6);
            if (!Pad || Pad->Grade>.80) return {};
        }
        X+=4*DX;
        Y+=4*DY;
    }
    return R;
}

// Select only from the complete, fresh result of Replay, Pinch or West. No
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

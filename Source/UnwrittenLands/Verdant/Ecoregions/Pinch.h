#pragma once
#include "Frozen.h"

namespace Verdant::Ecoregions::Traverse
{
// Independent study of the Spring140C obstruction at Wildwood vertex 65.
// The original survey is never edited in place. This is only a terrain and
// signed parent veto. Live two-way sweeps are mandatory for the entire route.
enum class Bypass : unsigned { None, North, South, Shelf };
enum class Reject : unsigned { None, Identity, Site, Trunk, Footprint, Grade };
struct Inspection
{
    Reject Why=Reject::None;
    double X=0.,Y=0.,MaxGrade=0.;
};
// Shelf is a preflight candidate only. It avoids projected stock boxes
// 927, 952, 953 and 1010. Item 923 still overlaps edges 2-3 and 3-4.
// Preserve the real support sweep there and abort on any obstruction.
inline std::optional<Route> ShelfTape(const V::World& W,const Trees& T,Inspection& Out)
{
    constexpr std::string_view Moves=
        "ENNNEEEEENENESEEEEEEEEEEESSSEEEEEENEENNWNNNWWWWNNEENNENEENNNEENEEENEESEEEENNNENN";
    Out={};
    auto Fail=[&](Reject Why)->std::optional<Route> { Out.Why=Why; return {}; };
    if (W.Digest!=CoveSelection::Wildwood.Digest || Moves.empty() || Moves.size()>128)
        return Fail(Reject::Identity);
    const auto Base=Replay(W,T,Survey::Primary);
    if (!Base || Base->Path.size()!=77) return Fail(Reject::Identity);
    Route R{W.Digest,T.Snapshot(),Survey::Primary,{},{}};
    R.Path.reserve(Moves.size()+1);
    R.Path.push_back(Base->Path.front());
    std::vector<unsigned> Blocked(V::Count);
    constexpr double Radius=.4401;
    Search::MaskTrunks(T,Radius,Blocked);
    unsigned StopIndex=1;
    for (char Move:Moves)
    {
        const auto A=R.Path.back();
        const int X=A.X+4*((Move=='E')-(Move=='W'));
        const int Y=A.Y+4*((Move=='N')-(Move=='S'));
        Out.X=X; Out.Y=Y;
        if (Y< -40 || Y>100 || X< -100 || X>132 ||
            std::any_of(R.Path.begin(),R.Path.end(),[&](const Point& Q){return Q.X==X && Q.Y==Y;}))
            return Fail(Reject::Site);
        const auto S=W.At(X,Y);
        if (!S || !Detail::ValidSite(*S)) return Fail(Reject::Site);
        const int K=V::Index(128+std::min(A.X,X)/4,128+std::min(A.Y,Y)/4);
        if (Blocked[K]&(A.X==X ? 2u : 1u)) return Fail(Reject::Trunk);
        for (int J=0;J<=16;++J)
        {
            Out.X=std::lerp(double(A.X),double(X),J/16.);
            Out.Y=std::lerp(double(A.Y),double(Y),J/16.);
            const auto Pad=Terra::Woodland::Footprint(W,Out.X,Out.Y,std::hypot(.125,Radius)+1.e-6);
            if (!Pad) return Fail(Reject::Footprint);
            Out.MaxGrade=std::max(Out.MaxGrade,Pad->Grade);
            if (Pad->Grade>.80) return Fail(Reject::Grade);
        }
        R.Path.push_back({X,Y,S->ElevationM});
        if (StopIndex<Stops && R.Path.back()==Base->Path[Base->Stations[StopIndex]])
        {
            R.Stations[StopIndex]=unsigned(R.Path.size()-1);
            ++StopIndex;
        }
    }
    if (StopIndex!=Stops || R.Path.back()!=Base->Path.back()) return Fail(Reject::Identity);
    // Preserve the approach and departure bearing at every station.
    for (unsigned I=0;I<Stops;++I)
    {
        const unsigned A=R.Stations[I],B=Base->Stations[I];
        if ((I && R.Path[A-1]!=Base->Path[B-1]) ||
            (I+1<Stops && R.Path[A+1]!=Base->Path[B+1])) return Fail(Reject::Identity);
    }
    return R;
}

inline std::optional<Route> Pinch(const V::World& W,const Trees& T,Bypass Side,Inspection& Out)
{
    Out={};
    if (Side==Bypass::Shelf) return ShelfTape(W,T,Out);
    const auto Fail=[&](Reject Why)->std::optional<Route> { Out.Why=Why; return {}; };
    if (W.Digest!=CoveSelection::Wildwood.Digest ||
        (Side!=Bypass::North && Side!=Bypass::South)) return Fail(Reject::Identity);
    auto R=Replay(W,T,Survey::Primary);
    if (!R || R->Path.size()!=77 || R->Stations.back()!=76 ||
        R->Path[64].X!=72 || R->Path[64].Y!=36 || R->Path[65].X!=76 ||
        R->Path[65].Y!=36 || R->Path[66].X!=80 || R->Path[66].Y!=36)
        return Fail(Reject::Identity);
    const int Y=Side==Bypass::North ? 40 : 32;
    std::array<Point,3> Around{};
    for (int I=0;I<3;++I)
    {
        const int X=72+4*I;
        Out.X=X; Out.Y=Y;
        const auto Site=W.At(X,Y);
        if (!Site || !Detail::ValidSite(*Site) ||
            std::any_of(R->Path.begin(),R->Path.end(),[&](const Point& P){return P.X==X && P.Y==Y;}))
            return Fail(Reject::Site);
        Around[I]={X,Y,Site->ElevationM};
    }
    R->Path.erase(R->Path.begin()+65);
    R->Path.insert(R->Path.begin()+65,Around.begin(),Around.end());
    for (unsigned& Station:R->Stations)
    {
        if (Station==65) return Fail(Reject::Identity);
        if (Station>65) Station+=2;
    }
    std::vector<unsigned> Blocked(V::Count);
    constexpr double Radius=.4401; // includes the accepted component tolerance
    Search::MaskTrunks(T,Radius,Blocked);
    for (unsigned I=64;I<68;++I)
    {
        const auto& A=R->Path[I];
        const auto& B=R->Path[I+1];
        Out.X=A.X; Out.Y=A.Y;
        const int K=V::Index(128+std::min(A.X,B.X)/4,128+std::min(A.Y,B.Y)/4);
        if (Blocked[K]&(A.X==B.X ? 2u : 1u)) return Fail(Reject::Trunk);
        // Closed query discs at 25 cm intervals cover the entire swept
        // radius, including ridge diagonals, between consecutive samples.
        for (int J=0;J<=16;++J)
        {
            Out.X=std::lerp(double(A.X),double(B.X),J/16.);
            Out.Y=std::lerp(double(A.Y),double(B.Y),J/16.);
            const auto Pad=Terra::Woodland::Footprint(W,Out.X,Out.Y,std::hypot(.125,Radius)+1.e-6);
            if (!Pad) return Fail(Reject::Footprint);
            Out.MaxGrade=std::max(Out.MaxGrade,Pad->Grade);
            if (Pad->Grade>.80) return Fail(Reject::Grade);
        }
    }
    return R;
}
}

#pragma once
#include "MillHistory.h"
#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

namespace Echoes
{
// SI metres in the reach frame, +X toward the water and +Y upstream.
// Owner adapters sample the collision surface, the *same* wet classification
// and the protected walk, roots, claims, camera and passage envelopes.
struct Ground
{
    double Z=0., Stage=0., Grade=0.;
    bool Valid=false, Wet=false, Reserved=false;
    bool Dry() const
    {
        return Valid && std::isfinite(Z) && std::isfinite(Grade) && Grade>=0. && Grade<=.35 &&
            !Wet && !Reserved;
    }
};
struct Point
{
    double X=0., Y=0., Z=0.;
    bool operator==(const Point&) const = default;
};
struct Reach
{
    Key Id=0;
    double X=0., Y=0.;
    // The water owner must identify a connected reach. Geometry does not
    // certify available power. No implied withdrawal or change to terrain.
    Key Feed=0, Tail=0;
    bool Connected=false;
    double RunnerX=3.6;
};
struct Site
{
    History Past{};
    Key ReachId=0, Feed=0, Tail=0, Recipe=0, Terrain=0;
    Point Floor, Cottage, Wheel;
    Point Cut, Abutment;
    unsigned Risers=0;
    std::array<double,4> Bed{};
    std::vector<Point> Path, Approach;
    bool operator==(const Site&) const = default;
};

template<class Read>
std::optional<Site> Survey(const History& Past,Key Recipe,Key Terrain,const Reach& R,const Read& Sample)
{
    if (!Past.Valid() || !Recipe || !Terrain || !R.Id || !R.Feed || !R.Tail ||
        R.Feed==R.Tail || !R.Connected || !std::isfinite(R.X) || !std::isfinite(R.Y)) return {};
    const auto At=[&](double X,double Y){return Sample(R.X+X,R.Y+Y);};
    if (!(R.RunnerX>=3.6 && R.RunnerX<=6.5)) return {};
    const auto Pool=At(R.RunnerX,0.);
    if (!Pool.Valid || Pool.Reserved || !Pool.Wet || !std::isfinite(Pool.Stage) ||
        !std::isfinite(Pool.Z) || Pool.Stage-Pool.Z<.20) return {};
    for (double Y : {-1.25,-.6,0.,.6,1.25})
        for (double X : {R.RunnerX-.35,R.RunnerX,R.RunnerX+.35})
        {
            const auto Q=At(X,Y);
            if (!Q.Valid || Q.Reserved || !Q.Wet || !std::isfinite(Q.Stage) || !std::isfinite(Q.Z) ||
                Q.Stage-Q.Z<.16 || std::abs(Q.Stage-Pool.Stage)>.27) return {};
        }
    Site S{Past,R.Id,R.Feed,R.Tail,Recipe,Terrain,{},{},{},{},{},0,{},{},{}};
    auto Pad=[&](double X,double Y,int Radius,Point& Floor)
    {
        double Low=1.e10,High=-1.e10;
        for (int I=-Radius;I<=Radius;++I)
            for (int J=-Radius;J<=Radius;++J)
            {
                const auto Q=At(X+.4*I,Y+.4*J);
                if (!Q.Dry()) return false;
                Low=std::min(Low,Q.Z); High=std::max(High,Q.Z);
            }
        Floor={R.X+X,R.Y+Y,High+.04};
        return High-Low<=.64;
    };
    if (!Pad(0.,0.,5,S.Floor) || S.Floor.Z<Pool.Stage+.1 || S.Floor.Z>Pool.Stage+1.6) return {};
    // Uphill house varies with actual support. Preserve a completely separate
    // island of decay and a wide walking lane between buildings.
    bool Found=false;
    for (double Y : {3.,-3.,5.,-5.})
        if (Pad(-7.,Y,4,S.Cottage) && S.Cottage.Z>S.Floor.Z+.08)
        {
            bool Access=true;
            for (double X=-5.4; X<=-3.6; X+=.3)
            {
                const auto Q=At(X,Y);
                if (!Q.Dry()) Access=false;
            }
            // Select short masonry steps ending within one 16 cm rise of
            // the measured landing. Never narrow the bypass to fit them.
            for (unsigned N=0;Access && N<=4;++N)
            {
                const double X=-5.4+.27*N;
                const auto Landing=At(X,Y);
                if (!Landing.Dry() || !At(X,Y-.55).Dry() || !At(X,Y+.55).Dry()) continue;
                const double Rise=S.Cottage.Z-.16*N-Landing.Z;
                if (Rise>=-.025 && Rise<=.16) {S.Risers=N;Found=true;break;}
            }
            if (Found) break;
        }
    if (!Found) return {};
    const auto Cut=At(1.4,-2.87), Bank=At(.68,-4.18);
    if (!Cut.Dry() || !Bank.Dry() || !At(-.48,-4.18).Dry() || !At(1.84,-4.18).Dry()) return {};
    S.Cut={R.X+1.4,R.Y-2.87,Cut.Z};
    S.Abutment={R.X+.68,R.Y-4.18,Bank.Z};
    S.Wheel={R.X+R.RunnerX,R.Y,Pool.Stage+1.12};
    if (S.Wheel.Z<S.Floor.Z+.37) return {};
    for (unsigned I=0;I<S.Bed.size();++I)
    {
        const auto Q=At(R.RunnerX+(I%2 ? .52 : -.52),I<2 ? 0. : 1.87);
        if (!Q.Valid || Q.Reserved || !std::isfinite(Q.Z) || Q.Z>S.Wheel.Z-.24 ||
            S.Wheel.Z-Q.Z>3.6) return {};
        S.Bed[I]=Q.Z;
    }
    for (double X=2.;X<R.RunnerX-.35;X+=.2)
    {
        const auto Q=At(X,0.);
        if (!Q.Valid || Q.Reserved || !std::isfinite(Q.Z) || Q.Z>S.Wheel.Z-.24) return {};
    }
    // The streamside bend leads to a side door. The trail remains usable
    // even when every opening is closed and the bridge is gone.
    for (int I=-18;I<=18;++I)
    {
        const double Y=.5*I, X=-3.6+std::clamp((-Y-4.)*.45,0.,2.);
        const auto Q=At(X,Y);
        if (!Q.Dry() || !At(X-.65,Y).Dry() || !At(X+.65,Y).Dry() ||
            (!S.Path.empty() && std::abs(S.Path.back().Z-Q.Z)>.19)) return {};
        S.Path.push_back({R.X+X,R.Y+Y,Q.Z});
    }
    for (double X : {-3.,-2.5,-2.})
    {
        const auto Q=At(X,0.);
        if (!Q.Dry() || std::abs(Q.Z-S.Floor.Z)>.18) return {};
    }
    return S;
}

// Link to the nearer trail end. Keep the existing route clear of new
// paving, including the protected bend at the start. Reserved ground beyond
// the approach apron is a blocker, never a request for vegetation removal.
template<class Read>
bool FromBend(Site& S,Point Bend,const Read& Sample)
{
    if (S.Path.size()!=37 || !S.Approach.empty()) return false;
    const Point End=Bend.Y>S.Floor.Y ? S.Path.back() : S.Path.front();
    const double DX=End.X-Bend.X,DY=End.Y-Bend.Y,D=std::hypot(DX,DY);
    if (!(D>=6. && D<=100.)) return false;
    const int Steps=int(std::ceil(D/.4));
    std::vector<Point> Stones;
    for (int I=0;I<=Steps;++I)
    {
        const double T=double(I)/Steps,X=Bend.X+DX*T,Y=Bend.Y+DY*T;
        for (double Across : {-.55,0.,.55})
        {
            const auto G=Sample(X+Across*DY/D,Y-Across*DX/D);
            if (!G.Dry()) return false;
            if (Across==0. && I<Steps) Stones.push_back({X,Y,G.Z});
        }
    }
    S.Approach=std::move(Stones);
    return true;
}

// Only new, owner-selected regions are eligible. Existing regions (including
// absences and lost pins) never fall through to generation. On read, changes
// to the terrain signature require Core recovery, not a different candidate.
enum class Region { New, Absent, Pinned, Unknown };
template<class Read>
std::optional<Site> Select(Region State,const Site* Pin,const History& Past,Key Recipe,Key Terrain,
                           std::span<const Reach> Candidates,const Read& Sample)
{
    if (State==Region::Pinned && Pin && Pin->Past==Past && Pin->Terrain==Terrain &&
        Terrain && Past.Valid() && Pin->ReachId && Pin->Recipe && Pin->Path.size()==37 &&
        Pin->Risers<=4 && Pin->Feed && Pin->Tail && Pin->Feed!=Pin->Tail && Pin->Approach.size()<=250)
    {
        const auto Finite=[](Point P){return std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z);};
        if (Finite(Pin->Floor) && Finite(Pin->Cottage) && Finite(Pin->Wheel) && Finite(Pin->Cut) && Finite(Pin->Abutment) &&
            std::all_of(Pin->Bed.begin(),Pin->Bed.end(),[&](double Z)
                {return Z<=Pin->Wheel.Z-.24 && Z>=Pin->Wheel.Z-3.6;}) &&
            std::all_of(Pin->Path.begin(),Pin->Path.end(),Finite) &&
            std::all_of(Pin->Approach.begin(),Pin->Approach.end(),Finite)) return *Pin;
        return {};
    }
    if (State!=Region::New || Pin || Candidates.size()>512) return {};
    std::optional<Site> Best;
    for (const auto& R : Candidates)
    {
        for (const auto& Other : Candidates)
            if (&Other!=&R && Other.Id==R.Id) return {};
        if (Best && R.Id>Best->ReachId) continue;
        if (auto Fit=Survey(Past,Recipe,Terrain,R,Sample)) Best=std::move(Fit);
    }
    return Best;
}
}

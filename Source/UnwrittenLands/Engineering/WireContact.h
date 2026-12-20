#pragma once
#include "Forge.h"
#include "Strand.h"
#include <optional>

namespace Ingenuity::Forge::Jacket
{
using Flex::Point;
using Flex::ContactDetail::Lower;
using Flex::ContactDetail::Upper;

inline Point At(Vec V) {return {V.X,V.Y,V.Z};}

// Valid for one redraw only. A populated board has up to 24 leads.
// Prepare each pair of fixed end sleeves once, then share that geometry
// across all proximity checks without changing contact order or ranking.
struct Sleeves
{
    WireDetail::Lead Paths[MaxWires];
    bool Valid[MaxWires]{};
    bool Flares=false;
    explicit Sleeves(const Layout& L,bool IncludeFlares=false):Flares(IncludeFlares)
    {
        if (L.Count<0 || L.Count>MaxParts || L.Wires<0 || L.Wires>MaxWires) return;
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            const int A=L.Index(W.A),B=L.Index(W.B);
            Valid[I]=A>=0 && B>=0 && Paths[I].SetEnds(L.Parts[A],L.Parts[B],W);
        }
    }
};

// Rebuilt on installation edits only. Rank by proximity to the nominal
// chord, rejecting anything farther than all the available slack permits.
inline Flex::ContactSet Nearby(const Layout& L,int Slot,Point A,Point B,double Length,double Radius,std::uint32_t Held=0,
                              const Sleeves* Prepared=nullptr,const Wire* Instrument=nullptr)
{
    constexpr int Limit=Flex::ContactSet::Capacity;
    Flex::ContactSet Result;
    if ((Instrument ? Slot!=-1 : Slot<0 || Slot>=L.Wires) || !(Length>0. && Radius>0.)) return Result;
    const Point D=B-A;
    const double Reach=.5*std::sqrt(std::max(0.,Length*Length-D.Dot(D)))+Radius+.5;
    struct Candidate
    {
        double Gap;
        int PartIndex;
        Point Start,End;
        double SleeveRadius=0.;
    };
    Candidate Queue[Limit]{};
    int Count=0;
    auto Offer=[&](Candidate Q)
    {
        if (Q.Gap>Reach) return;
        int J=Count;
        while (J>0 && Q.Gap<Queue[J-1].Gap)
        {
            if (J<Limit) Queue[J]=Queue[J-1];
            --J;
        }
        if (J<Limit) {Queue[J]=Q;Count=std::min(Count+1,Limit);}
    };
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (Held && Held==P.Id) continue;
        const auto Axis=At(P.Axis()),Center=At(P.Pos);
        const double Half=P.Length*.5,Outer=P.Outside();
        Flex::ContactDetail::Solid Core;
        Core.Origin=Center-Axis*Half;
        Core.Other=Center+Axis*Half;
        Core.Radius=Outer;
        Offer({Core.Query(A,B,{-1.,0.,0.}).Gap,I,{},{}});
    }
    for (int I=0;I<L.Wires;++I)
    {
        if (I==Slot) continue;
        const auto& W=L.Cables[I];
        if (Held && (Held==W.A || Held==W.B)) continue;
        std::optional<WireDetail::Lead> Local;
        if (Prepared)
        {
            if (!Prepared->Valid[I]) continue;
        }
        else
        {
            const int M=L.Index(W.A),N=L.Index(W.B);
            if (M<0 || N<0 || !Local.emplace().SetEnds(L.Parts[M],L.Parts[N],W)) continue;
        }
        const auto& Route=Prepared ? Prepared->Paths[I] : *Local;
        for (int End=1;End<Route.Tip;++End)
        {
            if (End>=Route.First && End<Route.Last) continue;
            // Shared crimps are allowed to touch at the terminal.
            const auto& Self=Instrument ? *Instrument : L.Cables[Slot];
            if (End<Route.First ? Self.Uses(W.A,W.From) : Self.Uses(W.B,W.To)) continue;
            Flex::ContactDetail::Solid Sleeve;
            Sleeve.Origin=At(Route.Path[End]);
            Sleeve.Other=At(Route.Path[End+1]);
            Sleeve.Radius=Prepared && Prepared->Flares ?
                std::max(Route.BootCm(End),Route.BootCm(End+1)) : Route.JacketCm;
            Offer({Sleeve.Query(A,B,{-1.,0.,0.}).Gap,-1,Sleeve.Origin,Sleeve.Other,Sleeve.Radius});
        }
    }
    for (int I=0;I<Count;++I)
    {
        const auto& Q=Queue[I];
        if (Q.PartIndex<0) Result.AddCapsule(Q.Start,Q.End,Q.SleeveRadius+Radius);
        else
        {
            const auto& P=L.Parts[Q.PartIndex];
            const double Outer=P.Outside()+Radius;
            Result.AddBox(At(P.Pos),{.5*P.Length+Radius,Outer,Outer},At(P.Axis()),At(P.Side()));
        }
    }
    return Result;
}

// Separate the actual link interiors. AABB tests skip disjoint spans,
// and inverse weights keep all crimped ends fixed. Neither wire gets a
// world-space velocity from a positional correction.
struct Bounds
{
    Point Lo,Hi;
    Bounds()=default;
    Bounds(Point A,Point B,double R)
    {
        const Point Pad{R,R,R};
        Lo=Lower(A,B)-Pad; Hi=Upper(A,B)+Pad;
    }
    bool Near(Point A,Point B) const
    {
        return A.X<=Hi.X && A.Y<=Hi.Y && A.Z<=Hi.Z && B.X>=Lo.X && B.Y>=Lo.Y && B.Z>=Lo.Z;
    }
};

// Cache the swept boxes once per cord. At maximum capacity this replaces
// 276 full-curve scans with 24, and skips all pairs in a sleeping harness.
template<int N>
struct Sweep
{
    std::array<Point,N+1> Old,Rest{};
    double Still=0.;
    bool Pressed=false;
    void Settle(Flex::Span<N>& Cord,double Seconds)
    {
        if (!Pressed || Cord.Sleeping) {Still=0.;return;}
        double Drift=0.;
        for (int I=0;I<=N;++I)
        {
            const Point V=Cord.Nodes[I]-Rest[I];
            Drift=std::max(Drift,V.Dot(V));
        }
        if (!Still || Drift>.02*.02) {Rest=Cord.Nodes;Still=0.;}
        Still+=std::clamp(Seconds,0.,.05);
        if (Still>.45) {Cord.Park(); Still=0.;}
    }
    Bounds All,Links[N];
    void Begin(const Flex::Span<N>& Cable) {Old=Cable.Nodes;}
    void End(const Flex::Span<N>& Cable,double Radius)
    {
        All=Bounds(Old[0],Cable.Nodes[0],Radius);
        Point A=All.Lo,B=All.Hi;
        for (int I=0;I<N;++I)
        {
            const Bounds Box(Old[I+1],Cable.Nodes[I+1],Radius);
            Links[I]=Bounds(Lower(A,Box.Lo),Upper(B,Box.Hi),0.);
            All.Lo=Lower(All.Lo,Box.Lo);
            All.Hi=Upper(All.Hi,Box.Hi);
            A=Box.Lo; B=Box.Hi;
        }
    }
};

// Find the earliest blocking plane of two moving links, including a pluck
// that would carry one completely through the other within a single frame.
struct Touch
{
    Point Normal;
    double Along=0.,Across=0.,Depth=0.;
    bool Find(Point A,Point B,Point C,Point D,Point DA,Point DB,Point DC,Point DD,double Radius)
    {
        Flex::ContactDetail::Solid Other;
        Other.Radius=Radius;
        double T=0.;
        for (int Attempt=0;Attempt<=8;++Attempt)
        {
            if (Attempt==8) T=1.;
            Other.Origin=C+DC*T;
            Other.Other=D+DD*T;
            const auto Left=A+DA*T,Right=B+DB*T;
            const auto Q=Other.Query(Left,Right,{-1.,0.,0.});
            Normal=Q.Outward;
            if (Q.Gap<1.e-6)
            {
                Along=Q.Along;
                const Point Hit=Left+(Right-Left)*Along;
                const Point Edge=Other.Other-Other.Origin;
                Across=std::clamp((Hit-Other.Origin).Dot(Edge)/std::max(1.e-10,Edge.Dot(Edge)),0.,1.);
                const auto Change=DA+(DB-DA)*Along-DC-(DD-DC)*Across;
                Depth=-Q.Gap-(1.-T)*Change.Dot(Normal);
                if (Depth>.005) return true;
                if (T>=1.) return false;
                T=1.;
                continue;
            }
            const double Closing=std::max(DC.Dot(Normal),DD.Dot(Normal))-std::min(DA.Dot(Normal),DB.Dot(Normal));
            if (Closing<=1.e-10 || Q.Gap>Closing*(1.-T)) return false;
            T+=Q.Gap/Closing;
        }
        return false;
    }
};
template<int N>
inline bool Separate(Flex::Span<N>& A,Flex::Span<N>& B,double Clearance,const Sweep<N>& L,const Sweep<N>& R)
{
    if (!(Clearance>0.) || !L.All.Near(R.All.Lo,R.All.Hi)) return false;
    bool Changed=false;
    for (int I=0;I<N;++I)
    {
        if (!L.Links[I].Near(R.All.Lo,R.All.Hi)) continue;
        for (int J=0;J<N;++J)
        {
            if (!L.Links[I].Near(R.Links[J].Lo,R.Links[J].Hi)) continue;
            Touch Q;
            if (!Q.Find(L.Old[I],L.Old[I+1],R.Old[J],R.Old[J+1],
                A.Nodes[I]-L.Old[I],A.Nodes[I+1]-L.Old[I+1],
                B.Nodes[J]-R.Old[J],B.Nodes[J+1]-R.Old[J+1],Clearance)) continue;
            const double WA=I>0 ? 1.-Q.Along : 0.,WB=I+1<N ? Q.Along : 0.;
            const double WC=J>0 ? 1.-Q.Across : 0.,WD=J+1<N ? Q.Across : 0.;
            const double Sum=WA*WA+WB*WB+WC*WC+WD*WD;
            if (Sum<1.e-5) continue;
            const auto Push=Q.Normal*(Q.Depth/std::max(.25,Sum));
            Changed|=A.ShiftNode(I,Push*WA);
            Changed|=A.ShiftNode(I+1,Push*WB);
            Changed|=B.ShiftNode(J,Push*(-WC));
            Changed|=B.ShiftNode(J+1,Push*(-WD));
        }
    }
    return Changed;
}

// Shared by the bench and the standalone stress run. A second pass handles
// three-way contact. Re-project against hard fixtures before rendering.
template<class Cords>
inline void Resolve(Cords& Lines,int Count,bool* Redraw,double Seconds)
{
    bool Moved=false;
    for (int I=0;I<Count;++I)
    {
        Lines[I].Trace.Pressed=false;
        Moved|=Redraw[I];
    }
    for (int Pass=0;Moved && Pass<2;++Pass)
    {
        Moved=false;
        bool Touched[MaxWires]{};
        for (int I=0;I<Count;++I)
        {
            auto& Cord=Lines[I];
            if (!Cord.Exposed) continue;
            if (Pass) Cord.Trace.Begin(Cord.Span.Body);
            Cord.Trace.End(Cord.Span.Body,Cord.Gauge);
        }
        for (int I=0;I<Count;++I)
        {
            auto& First=Lines[I];
            if (!First.Exposed) continue;
            for (int J=I+1;J<Count;++J)
            {
                auto& Second=Lines[J];
                if ((!Redraw[I] && !Redraw[J]) || !Second.Exposed) continue;
                if (Separate(First.Span.Body,Second.Span.Body,First.Gauge+Second.Gauge,First.Trace,Second.Trace))
                {
                    Touched[I]=Touched[J]=Redraw[I]=Redraw[J]=true;
                    First.Trace.Pressed=Second.Trace.Pressed=true;
                    Moved=true;
                }
            }
        }
        for (int I=0;I<Count;++I) if (Touched[I]) Lines[I].Span.Body.RecheckSolids();
    }
    for (int I=0;I<Count;++I) if (Lines[I].Exposed)
        Lines[I].Trace.Settle(Lines[I].Span.Body,Seconds);
}
}

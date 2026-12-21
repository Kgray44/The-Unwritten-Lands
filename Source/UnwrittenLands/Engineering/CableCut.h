#pragma once
#include "CableDrag.h"
#include "CableEnds.h"

namespace Ingenuity::Forge::Cable::Cutter
{
using Point=Flex::Point;
using Key=std::uint64_t;
struct Interval
{
    int Span=-1;
    double LeftCm=0.,RightCm=0.,PaidCm=0.,RestCm=0.;
    // If cut on a pivot, the original saddle stays on exactly one side.
    int PivotIndex=-1;
};
inline int Clips(const Path& P)
{
    int N=0;
    if (P.Count<=Path::Max) for (int I=0;I<=P.Count;++I) if (P.Pins[I].Clip) ++N;
    return N;
}
inline double Slack(const Path& P)
{
    double S=0.;
    if (P.Valid()) for (int I=0;I<P.Count;++I)
        S+=std::max(0.,P.LengthCm[I]-(P.Pins[I+1].At-P.Pins[I].At).Size());
    return S;
}
// Material coordinates, not the projected chord or stretched length.
// A surveyed span has individual stations. Free spans pay out uniformly.
inline bool Locate(const Path& P,const Grip& G,Interval& Out)
{
    if (!P.Valid() || G.Span<0 || G.Span>=P.Count || G.Link<0 || G.Link>=P.Links ||
        !(G.Fraction>=0. && G.Fraction<=1.) || !Flex::ContactDetail::FiniteCm(G.At)) return false;
    Interval D;
    D.Span=G.Span;
    const double Full=P.LengthCm[G.Span],Min=2.*P.RadiusCm()+.01;
    D.LeftCm=P.Beds[G.Span] ? P.Beds[G.Span]->Distance(G.Link,G.Fraction) :
        Full*((G.Link+G.Fraction)/P.Links);
    if (D.LeftCm<=Min || Full-D.LeftCm<=Min)
    {
        const int Pin=G.Span+(D.LeftCm>Full*.5);
        if (!Pin || Pin==P.Count) return false;
        D.PivotIndex=Pin; D.Span=Pin-1; D.LeftCm=P.LengthCm[D.Span];
    }
    D.RightCm=D.PivotIndex<0 ? Full-D.LeftCm : P.LengthCm[D.PivotIndex];
    D.PaidCm=D.LeftCm+P.Pins[0].SleeveCm;
    for (int I=0;I<D.Span;++I) D.PaidCm+=P.LengthCm[I];
    D.RestCm=P.TotalCm()-D.PaidCm;
    if (!(D.PaidCm>Min && D.RestCm>Min)) return false;
    Out=D;
    return true;
}
inline Point Outlet(const Path& P,int Side)
{
    if (P.Exit[Side]!=Point{}) return P.Exit[Side];
    return Side ? P.Pins[P.Count].At-P.Pins[P.Count-1].At : P.Pins[0].At-P.Pins[1].At;
}
// SeatBoth is never allowed to invent an extra clip. The host measures
// each resting end and later rechecks the full paths against the scene.
template<class Settle>
bool Divide(const Path& Original,const Grip& Hit,Key A,Key B,Settle SeatBoth,Path& Left,Path& Right)
{
    Interval D;
    if (!A || !B || A==B || A==Original.Ticket || B==Original.Ticket ||
        !Locate(Original,Hit,D) || &Left==&Right || &Original==&Left || &Original==&Right) return false;
    Path L{},R{};
    L.Stock=R.Stock=Original.Stock;
    L.Ticket=A; R.Ticket=B; L.Revision=R.Revision=1;
    L.Count=D.Span+1;
    const int Start=D.PivotIndex<0 ? D.Span : D.PivotIndex;
    R.Count=Original.Count-Start;
    for (int I=0;I<L.Count;++I)
    {
        L.Pins[I]=Original.Pins[I];
        L.LengthCm[I]=Original.LengthCm[I];
        if (I+1<L.Count || D.PivotIndex>=0) L.Beds[I]=Original.Beds[I];
    }
    for (int I=0;I<R.Count;++I)
    {
        R.Pins[I+1]=Original.Pins[Start+I+1];
        R.LengthCm[I]=Original.LengthCm[Start+I];
        if (I) R.Beds[I]=Original.Beds[Start+I];
    }
    L.LengthCm[L.Count-1]=D.LeftCm; R.LengthCm[0]=D.RightCm;
    L.Exit[0]=Outlet(Original,0); R.Exit[1]=Outlet(Original,1);
    auto& End=L.Pins[L.Count];
    auto& Begin=R.Pins[0];
    const auto& Near=L.Pins[L.Count-1];
    const auto& Far=R.Pins[1];
    const auto Cut=D.PivotIndex>=0 ? Original.Pins[D.PivotIndex].At : Hit.At;
    if (D.PivotIndex>=0) End=Original.Pins[D.PivotIndex];
    else if (!SeatBoth(0,Cut,Near,D.LeftCm,End) || End.Clip) return false;
    if (!SeatBoth(1,Cut,Far,D.RightCm,Begin) || Begin.Clip ||
        Begin.Hit.Mount.Id==End.Hit.Mount.Id) return false;
    const auto Axis=Far.At-Near.At;
    auto Across=Flex::ContactDetail::Cross({0.,0.,1.},Axis);
    if (Across.Size()<.001) Across={1.,0.,0.};
    L.Exit[1]=Across; R.Exit[0]=Across*(-1.);
    if (!L.Valid() || !R.Valid() || Clips(L)+Clips(R)!=Clips(Original) ||
        std::abs(L.TotalCm()+R.TotalCm()-Original.TotalCm())>1.e-7) return false;
    Left=L; Right=R;
    return true;
}

// Quote per installation. A successful spend retires the quote before
// removing anything; a late Yes, changed endpoint or different target fails.
struct Quote
{
    Stamp Subject{};
    Key Binding=0,Frame=0;
    double Cm=0.;
    int Owned=0;
    void Clear() {*this={};}
    void Arm(Key Tool,Key Now,Stamp Identity,double Length,int Count)
    {
        Clear();
        if (Tool && Identity.Id && Identity.Revision && Copper::FiniteValue(Length) && Length>0. && Count>=0)
            *this={Identity,Tool,Now,Length,Count};
    }
    bool Current(Key Tool,Key Now,Stamp Identity,double Length,int Count) const
    {
        return Tool && Binding==Tool && Now>=Frame && Now-Frame<=600 &&
            Subject==Identity && Cm==Length && Owned==Count;
    }
    void Arm(Key Tool,Key Now,const Ends& E)
    {
        Clear();
        if (E.Routed()) Arm(Tool,Now,E.Seen(),E.LengthCm(),Clips(*E.Routed()));
    }
    bool Current(Key Tool,Key Now,const Ends& E) const
    {
        return E.Routed() && Current(Tool,Now,E.Seen(),E.LengthCm(),Clips(*E.Routed()));
    }
    bool Spend(Key Tool,Key Now,const Ends& E)
    {
        const bool OK=Current(Tool,Now,E);
        Clear();
        return OK;
    }
};
}

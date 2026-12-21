#pragma once
#include "CableCut.h"
#include "Spatial.h"

namespace Ingenuity::Forge::Cable::Cutter
{
// The two boots keep their actual curved lengths. The 12 moving links
// between them each own 1/12 of the remaining stock, regardless of sag.
inline bool OnJumper(const Wire& W,const Spatial::Polyline& Points,int Link,double Fraction,Interval& Out)
{
    using Shape=WireDetail::Lead;
    constexpr int Begin=Shape::First-1,End=Shape::Last-1;
    const double R=Copper::StockFor(W.Stock).RadiusCm();
    if (!W.Id || !W.A || !W.B || R<=0. || !Copper::FiniteValue(W.CutCm) || W.CutCm<=0. ||
        W.CutCm>1000. || Link<0 || Link>=Shape::Tip-1 || !(Fraction>=0. && Fraction<=1.)) return false;
    double BootA=0.,BootB=0.;
    for (int I=0;I<Shape::Tip-1;++I)
    {
        const double Step=(Points[I+1]-Points[I]).Norm();
        if (!Copper::FiniteValue(Step)) return false;
        if (I<Begin) BootA+=Step;
        if (I>=End) BootB+=Step;
    }
    const double Span=W.CutCm-BootA-BootB;
    if (Span<=0. || Span+1.e-6<(Points[End]-Points[Begin]).Norm()) return false;
    double Cm=0.;
    for (int I=0;I<=Link;++I)
    {
        const double Step=I>=Begin && I<End ? Span/Shape::Links : (Points[I+1]-Points[I]).Norm();
        Cm+=Step*(I==Link ? Fraction : 1.);
    }
    Cm=std::clamp(Cm,0.,W.CutCm);
    Out={0,Cm,W.CutCm-Cm,Cm,W.CutCm-Cm};
    return true;
}

inline bool Interior(const Wire& W,const Interval& D)
{
    const double Min=1.65+2.*Copper::StockFor(W.Stock).RadiusCm()+.01;
    return D.PaidCm>Min && D.RestCm>Min && std::abs(D.PaidCm+D.RestCm-W.CutCm)<1.e-7;
}

// An actual post supports the original end directly, with no extra clip
// or new terminal lead. The freshly severed end needs a verified seat.
inline bool Remainder(const Wire& W,const Interval& D,int Side,bool Signal,Key Ticket,Key Binding,
    Point At,Point Face,Path& Out)
{
    if (!Ticket || !Binding || !W.Id || !W.A || !W.B || W.From<0 || W.From>1 || W.To<0 || W.To>1 ||
        (Side!=0 && Side!=1) || !Interior(W,D) || !Flex::ContactDetail::FiniteCm(At) ||
        !Flex::ContactDetail::FiniteCm(Face) || std::abs(Face.Dot(Face)-1.)>1.e-6 ||
        !Copper::FiniteValue(W.CutCm) || W.CutCm>1000. || !(Copper::StockFor(W.Stock).RadiusCm()>0.)) return false;
    Path P;
    P.Ticket=Ticket; P.Revision=1; P.Stock=W.Stock; P.Count=1;
    P.LengthCm[0]=Side ? D.RestCm : D.PaidCm;
    auto& Post=P.Pins[Side];
    Post.Stud=Side ? W.B : W.A;
    Post.PostPin=Side ? W.To : W.From;
    Post.Signal=Signal;
    Post.SleeveCm=std::clamp(P.LengthCm[0]*.5,1.65,10.5);
    P.LengthCm[0]-=Post.SleeveCm;
    Post.At=At+Face*Post.SleeveCm;
    Post.Hit={{Ticket,Binding,At},Face,false};
    P.Exit[1-Side]=Face;
    Out=P;
    return true;
}
}

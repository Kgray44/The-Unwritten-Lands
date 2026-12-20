#pragma once
#include "../Engineering/LineDrive.h"
#include <array>
#include <optional>

// Geometry only. World cm, seconds, shared drive motion in SI. No drive
// ticket, steering input, load, or position correction is generated here.
namespace Tether::GroundEdge
{
namespace L=Ingenuity::LineV1;
using L::Point;
using Ingenuity::Flex::ContactDetail::Cross;
using Ingenuity::Flex::ContactDetail::FiniteCm;

struct Face
{
    L::Id Surface{},Index{};
    std::array<L::Id,3> Keys{};
    std::array<Point,3> Corners{};
    Point Normal{};

    double Side(Point P) const {return (P-Corners[0]).Dot(Normal);}
    bool Contains(Point P,double Margin) const
    {
        if (!Surface || !Index || !FiniteCm(P) || !FiniteCm(Normal) || Normal.Z<=0. ||
            std::abs(Normal.Size()-1.)>1.e-10 || !(std::abs(Side(P))<=.01)) return false;
        for (unsigned I=0;I<3;++I)
        {
            const auto J=(I+1)%3,K=(I+2)%3;
            const auto Edge=Corners[J]-Corners[I];
            const auto Inward=Cross(Normal,Edge);
            const double Size=Inward.Size();
            if (!Keys[I] || Keys[I]==Keys[J] || !FiniteCm(Corners[I]) ||
                !(std::abs(Side(Corners[I]))<=.01) || !(Size>.01)) return false;
            const double Other=Inward.Dot(Corners[K]-Corners[I]);
            if (!(std::abs(Other)>.01*Size) ||
                !((P-Corners[I]).Dot(Inward)*(Other>0. ? 1. : -1.)>Margin*Size)) return false;
        }
        return true;
    }
};
inline bool Adjacent(const Face& A,const Face& B)
{
    if (!A.Surface || A.Surface!=B.Surface || A.Index==B.Index ||
        !(A.Normal.Dot(B.Normal)>=.9961946980917455) ||
        (A.Normal-B.Normal).Size()<=1.e-5) return false;
    for (unsigned I=0;I<3;++I)
        for (unsigned J=0;J<3;++J)
        {
            const auto U=(I+1)%3,V=(J+1)%3;
            if (A.Keys[I]==B.Keys[V] && A.Keys[U]==B.Keys[J] &&
                A.Corners[I]==B.Corners[V] && A.Corners[U]==B.Corners[J])
                return A.Side(B.Corners[(J+2)%3])>0. && B.Side(A.Corners[(I+2)%3])>0.;
        }
    return false;
}

// A sweep with a shortened upright capsule retains the radius of its
// bottom sphere. Compare the two supporting centre heights using that
// radius and the same measured vertical walking gap on both sides.
struct Crossing
{
    L::FloorJoin Split{};
    Point FirstCm{},Centre{};
    double Radius{},Margin{};
    bool Fits(const Face& Next,const L::Proposal& P) const
    {
        return Split.Requested() && Next.Normal==Split.Normal &&
            (P.A.JoinTravelM*100.-FirstCm).Size()<1.e-6 &&
            P.A.JoinImpactNs.Dot(Next.Normal)>0. && P.ImpactJ>0. && P.BodyJ==-P.ImpactJ &&
            P.A.ImpulseNs==Point{} && P.B.ImpulseNs==Point{} && P.TensionN==0. &&
            Next.Contains(Centre+P.A.TravelM*100.-Next.Normal*Radius,Margin);
    }
};

inline std::optional<Crossing> Find(const Face& Old,const Face& Next,Point SphereCm,
    double RadiusCm,const L::Frame& F,const L::Proposal& Trial)
{
    const auto N=Old.Normal,M=Next.Normal;
    const double H=F.Seconds;
    if (!Adjacent(Old,Next) || !FiniteCm(SphereCm) || !FiniteCm(RadiusCm) ||
        RadiusCm<=0. || !F.PathClear || F.GroundNormal!=N || F.GroundJoin.Requested() ||
        F.A.Motion!=L::Mobility::Free || F.B.Motion!=L::Mobility::Fixed ||
        F.A.InvPrincipal!=Point{} || F.A.OmegaRadS!=Point{} || L::Steps(H)!=1 ||
        !Trial.Ticket || Trial.Tag!=F.Tag || Trial.Seconds!=H || Trial.GroundLifted ||
        Trial.EndsLine() || Trial.A.ImpulseNs!=Point{} || Trial.B.ImpulseNs!=Point{} ||
        Trial.TensionN!=0. || Trial.A.GroundNs.Dot(N)<=0.) return {};

    const double Gap=(Old.Side(SphereCm)-RadiusCm)/N.Z;
    if (!(Gap>=0. && Gap<=3.)) return {};
    const Point C=SphereCm-Point{0.,0.,Gap};
    const auto V=F.A.VelocityMs,G=F.A.AccelerationMs2;
    const auto A=G-N*G.Dot(N);
    // Bound the deviation from each straight chord by |g| h^2/8.
    // Inset both endpoints by that amount to exclude a third triangle.
    const double Inset=.01+12.5*G.Size()*H*H;
    if (!Old.Contains(C-N*RadiusCm,Inset) || !FiniteCm(V) || !FiniteCm(G) ||
        std::abs(V.Dot(N))>1.e-7 || G.Dot(N)>=0. || G.Dot(M)>=0.) return {};
    const auto Leg=[&](double T){return (V+A*(.5*T))*(T*100.);};
    const auto Height=[&](double T){return Next.Side(C+Leg(T))-RadiusCm;};
    if (!((Leg(H)-Trial.A.TravelM*100.).Size()<1.e-6) ||
        !(Height(0.)>0. && Height(H)<0.)) return {};

    // Opposite endpoint signs bracket one root of this quadratic.
    double Lo=0.,Hi=H;
    for (int I=0;I<40;++I)
    {
        const double Mid=(Lo+Hi)*.5;
        if (Height(Mid)>0.) Lo=Mid; else Hi=Mid;
    }
    const double T=(Lo+Hi)*.5;
    const auto First=Leg(T);
    if (!(T>0. && T<H && (V+A*T).Dot(M)< -1.e-7) ||
        !Old.Contains(C+First-N*RadiusCm,Inset) || !Next.Contains(C+First-M*RadiusCm,Inset)) return {};
    return Crossing{{M,T},First,C,RadiusCm,Inset};
}
}

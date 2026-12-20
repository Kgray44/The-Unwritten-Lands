#pragma once

#include "WildHold.h"
#include "../Engineering/ReelMounts.h"

namespace Tether::TreeGrip
{
namespace R=Ingenuity::Reel;
namespace L=Ingenuity::LineV1;
using L::Point;
using L::Id;
using Ingenuity::Flex::ContactDetail::FiniteCm;

// The folded attachment replaces the three claws on the installed shank.
// Frame is centred at the nose on the bark. +X points toward the stem
// centre, +Z is upright. All dimensions in this frame are centimetres.
inline constexpr double HalfHeight=12.,StandOff=4.,Back=4.,PadRadius=1.;
inline constexpr double MinRadius=14.,MaxRadius=17.5;
// A signed envelope for the actual struck band, across display tiers,
// wind, scars and registration error. It cannot replace any physical hit.
struct Sleeve
{
    Id Revision=0;
    double InsetCm=0.,BulgeCm=0.;
    bool Clear=false;
    bool operator==(const Sleeve&) const=default;
    bool Fits() const
    {
        return Revision && Clear && InsetCm>=0. && InsetCm<=6. &&
            BulgeCm>=0. && BulgeCm<=2.;
    }
    // The fit specifies free space to the inside edge, not the rail axis.
    double Opening() const {return Revision ? 5.1+PadRadius : StandOff;}
};

// The body offers the upcoming stamp to both start and end checks. The
// line has not yet accepted it. Never authorize jumps, rebinding or wrap.
inline bool ProposedStamp(const L::Stamp& Before,const L::Stamp& Offer)
{
    return Before.Step && Offer.Step && Before.Step+1==Offer.Step &&
        Before.Identity==Offer.Identity && Before.Route && Before.Route==Offer.Route;
}
struct Head
{
    R::Mount Socket{};
    Id AssemblyRevision=0,Instance=0;
    double SpringNPerM=0.,CompressionM=0.,Efficiency=0.;
    double PadLimitN=0.,ArmLimitNm=0.,CatchNs=0.;
    double CockJ() const {return 2.*SpringNPerM*CompressionM*CompressionM/Efficiency;}
    bool Fits(const R::Report& Kit) const
    {
        if (!Instance || AssemblyRevision!=Kit.Revision || Socket.Place!=R::Socket::Head ||
            Socket.Type!=R::Joint::Shank || !R::Matches(Kit,Socket) ||
            !FFittedLine::Ready(&Kit,Kit.Motor.Owner)) return false;
        for (double V:{CompressionM,Efficiency,PadLimitN,ArmLimitNm,CatchNs})
            if (!FiniteCm(V) || V<=0.) return false;
        return FiniteCm(SpringNPerM*.001) && SpringNPerM>0. && CompressionM<=.01 &&
            Efficiency<=1. && FiniteCm(CockJ()) && CockJ()>0.;
    }
};

// Owner's certified lower bounds on THIS stem and material pair.
// GripN is the allowable resultant per contact, RootNm the root moment.
struct Timber
{
    Id Feature=0,Revision=0;
    double Friction=0.,GripN=0.,RootN=0.,RootNm=0.,ShockNs=0.;
    bool Allowed=false;
    bool operator==(const Timber&) const=default;
};
struct Contact
{
    Id Feature=0;
    Point Local{},Normal{};
    bool Clear=false;
};
struct Bearing
{
    Point Position{},Force{};
};
struct Capacity
{
    double NormalN=0.,HoldN=0.,CatchNs=0.,WorkJ=0.;
    bool Rated(const R::Report& Kit) const
    {
        return HoldN>0. && CatchNs>0. && HoldN>=Kit.Motor.BrakeN && CatchNs>=Kit.Motor.CatchLimitNs;
    }
};
inline int Side(int I) {return (I&1) ? 1 : -1;}
inline int Level(int I) {return (I&2) ? 1 : -1;}
inline Point Pad(double Radius,int I) {return {Radius,Side(I)*Radius,Level(I)*HalfHeight};}

// Reactions on the head for a cable pulling at the nose. Differential
// tangential forces balance the moment caused by the radius offset.
inline Bearing Reaction(double Radius,int I,double Preload,Point PullN)
{
    const double S=Side(I),T=Level(I);
    return {Pad(Radius,I),{-.25*(PullN.X+T*Radius/HalfHeight*PullN.Z+S*PullN.Y),
        S*Preload-.25*PullN.Y,-.25*PullN.Z}};
}

inline Capacity Measure(const R::Report& Kit,const Head& Tool,const Timber& Wood,
    double Radius,double Height,const std::array<Contact,4>& Samples,double BarkSlope=0.,
    double OpeningCm=StandOff)
{
    if (!Tool.Fits(Kit) || !Wood.Allowed || !Wood.Feature || !Wood.Revision ||
        !FiniteCm(Radius) || Radius<MinRadius || Radius>MaxRadius ||
        !FiniteCm(Height) || Height<=HalfHeight+PadRadius) return {};
    for (double V:{Wood.Friction,Wood.GripN,Wood.RootN,Wood.RootNm,Wood.ShockNs})
        if (!FiniteCm(V) || V<=0.) return {};
    for (int I=0;I<4;++I)
    {
        const auto& P=Samples[I];
        if (!P.Clear || P.Feature!=Wood.Feature || !FiniteCm(P.Local) || !FiniteCm(P.Normal) ||
            (P.Local-Pad(Radius,I)).Size()>.05 ||
            (P.Normal-Point{0.,double(Side(I)),0.}).Size()>.002) return {};
    }
    // For any pull of magnitude F, normal is at least N-F/4 and the
    // tangent is at most F*Slope by Cauchy-Schwarz. Reserve a small
    // angular margin for measured normal error before evaluating friction.
    const double N=Tool.SpringNPerM*Tool.CompressionM;
    const double Ratio=Radius/HalfHeight;
    const double Slope=.25*std::sqrt(3.+Ratio*Ratio);
    // Subtract both the physical normal tolerance and the worst signed
    // bark slope from the friction cone. A rougher face can only derate.
    if (!(BarkSlope>=0. && BarkSlope<=.1)) return {};
    const double Loss=(.003+BarkSlope)/(1.-.003*BarkSlope);
    const double Mu=(Wood.Friction-Loss)/(1.+Loss*Wood.Friction);
    if (Mu<=0.) return {};
    const double Friction=Mu*N/(Slope+.25*Mu);
    if (!(OpeningCm>=StandOff && OpeningCm<=6.1)) return {};
    const double SpanCm=Radius+std::max(Back+2.,OpeningCm);
    const double ArmM=.01*std::sqrt(2.*SpanCm*SpanCm+
                                   (HalfHeight+2.)*(HalfHeight+2.));
    const double PadN=std::min({Tool.PadLimitN,Wood.GripN,Tool.ArmLimitNm/ArmM});
    // Triangle inequality on the normal and two tangential components.
    const double PerPad=(PadN-N)/std::sqrt(.0625+Slope*Slope);
    const double Root=Wood.RootNm/(.01*std::hypot(Height,Radius));
    const double Limit=std::min({Friction,PerPad,Root,Wood.RootN});
    if (!FiniteCm(Limit) || Limit<=0.) return {};
    return {N,Limit,std::min(Tool.CatchNs,Wood.ShockNs),Tool.CockJ()};
}

// Open laterally in front of the bark, extend uprights and parallel rails,
// then close all four compression shoes. Release reverses the order.
struct Pose
{
    double Reach=0.,Rise=0.,Depth=0.,Stroke=0.,Compression=0.;
};
inline Pose Shape(double Progress,double Radius,double CompressionM,double Opening=StandOff)
{
    auto Phase=[&](double Start,double Duration)
    {
        const double F=std::clamp((Progress-Start)/Duration,0.,1.);
        return F*F*(3.-2.*F);
    };
    return {1.+(Radius+Opening-1.)*Phase(0.,.23),.6+(HalfHeight-.6)*Phase(.23,.19),
        (Radius+Back)*Phase(.42,.32),Opening*Phase(.74,.18),CompressionM*100.*Phase(.92,.08)};
}

// Soft skirt around a rigid swept shoe. The backing is outboard of the
// highest bark. The lip spans to the measured low point, where the surface
// occludes it. Shape is presentation only, the carrier takes the reactions.
struct Lining
{
    double Inner,Outer,Seal;
};
inline Lining Skirt(const Pose& P,const Sleeve& Fit)
{
    const double End=P.Reach-std::max(0.,P.Stroke-PadRadius);
    const double Close=Fit.Fits() ? std::clamp((P.Stroke-PadRadius)/(Fit.Opening()-PadRadius),0.,1.) : 0.;
    return {End-PadRadius-Close*(Fit.InsetCm+.12),
            End+PadRadius+Close*Fit.BulgeCm,Close*(Fit.InsetCm+.12)};
}
}

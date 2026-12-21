#pragma once

#include "FittedLine.h"

namespace Tether::WildHold
{
namespace L=Ingenuity::LineV1;
using L::Point;
using L::Id;
using Ingenuity::Flex::ContactDetail::FiniteCm;

// The physical batch skips decorative stems. Look up the accepted row
// in Canopy::Parent order, never treat its HISM slot as a persistent ID.
template<class Canopy>
auto StemAt(const Canopy& Trees,unsigned Seed,int Limit,Point LocalCm)
    -> decltype(Trees.Parent(0))
{
    if (!FiniteCm(LocalCm) || Limit<=0 || Limit>32767) return {};
    const int I=int(std::floor(LocalCm.X/308.)),J=int(std::floor(LocalCm.Y/308.));
    if (I< -Limit || I>=Limit || J< -Limit || J>=Limit) return {};
    const Id Key=(Id(Seed)<<32)|(Id(J+Limit+1)<<16)|Id(I+Limit+1);
    std::size_t Lo=0,Hi=Trees.Count();
    while (Lo<Hi)
    {
        const auto Mid=Lo+(Hi-Lo)/2;
        const auto Stem=Trees.Parent(Mid);
        if (!Stem) return {};
        if (Stem->Id<Key) Lo=Mid+1;
        else if (Stem->Id>Key) Hi=Mid;
        else
        {
            const Point Pivot{100.*Stem->X,100.*Stem->Y,100.*Stem->Z};
            if (!FiniteCm(Pivot) || (LocalCm-Pivot).Size()>.1) return {};
            return Stem;
        }
    }
    return {};
}

// Only the straight side of the measured, upright physical trunk.
// Do not treat a canopy triangle, capsule end or exposed root as timber.
inline bool OnStem(Point FromCentre,Point Outward,double Radius,double HalfSegment,double AboveBase)
{
    if (!FiniteCm(FromCentre) || !FiniteCm(Outward) || !FiniteCm(Radius) ||
        !FiniteCm(HalfSegment) || !FiniteCm(AboveBase) || Radius<=0. || HalfSegment<=0. ||
        std::abs(FromCentre.Z)>=HalfSegment || AboveBase<=0. ||
        std::abs(Outward.Dot(Outward)-1.)>1.e-4) return false;
    const Point Radial{FromCentre.X,FromCentre.Y,0.};
    return std::abs(Radial.Size()-Radius)<=.1 && Radial.Dot(Outward)>.99*Radial.Size();
}

// Host-owned rated contact, AFTER the head has physically engaged the
// measured feature. Load axis points from anchor towards the free end.
// No coefficient, rating, penetration depth or permission is guessed here.
struct Grant
{
    L::End Pin{};
    Id Feature=0,Revision=0;
    Point Axis{};
    double MinCos=1.,ContinuousN=0.,ShockNs=0.;
    bool Authorized=false,Fixed=false,Engaged=false;
    bool operator==(const Grant&) const=default;
};

inline bool Valid(const Grant& G)
{
    return G.Authorized && G.Fixed && G.Engaged && G.Feature && G.Revision &&
        L::Detail::Valid(G.Pin) && FiniteCm(G.Axis) && std::abs(G.Axis.Dot(G.Axis)-1.)<1.e-5 &&
        FiniteCm(G.MinCos) && G.MinCos>=-1. && G.MinCos<=1. &&
        FiniteCm(G.ContinuousN) && G.ContinuousN>0. && FiniteCm(G.ShockNs) && G.ShockNs>0.;
}

struct Claim
{
    L::Key Shot{};
    Id Route=0;
    Grant Contact{};
    // Recheck on the live line and at the proposed capsule endpoint.
    // A rotated force can peel a hook off without moving the contact.
    bool Allows(const L::State& Cable,const L::Stamp& Expected,const Grant& Now,
        const Ingenuity::Reel::Report& Parts,Point TipCm) const
    {
        const auto& S=Cable.Current;
        if (Cable.Mode!=L::Phase::Latched || S.Tag!=Expected || Expected.Identity!=Shot ||
            Expected.Route!=Route || !L::Detail::Check(S,Cable.CapacityM).Ok ||
            !Valid(Now) || Now!=Contact || Now.Pin!=S.B ||
            !FFittedLine::Ready(&Parts,S.A.Body) || S.A.Component!=Parts.Device ||
            S.A.Generation!=Parts.Revision || Parts.Motor.BrakeN>Now.ContinuousN ||
            Parts.Motor.CatchLimitNs>Now.ShockNs || !L::Detail::WorldPoint(TipCm)) return false;
        const auto Within=[&](Point Tip)
        {
            const Point Span=Tip-Now.Pin.WorldCm;
            const double D=Span.Size();
            return D>0. && D<=100.*Cable.CapacityM+1.e-6 && Span.Dot(Now.Axis)>=Now.MinCos*D;
        };
        return Within(S.A.WorldCm) && Within(TipCm);
    }
};
}

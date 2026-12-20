#pragma once
#include "WildWarren.h"

namespace Wilds::Warren
{
// Exact survivors of the coupled 9/4/4 first-growth review. Keys only
// restrict membership. They never supply a position or create a resident.
struct Edition
{
    std::uint32_t Digest;
    std::uint64_t Snapshot,Receipt;
    unsigned Groups,Parts,Count;
    std::array<std::uint32_t,3> Keys;
};
inline constexpr Edition Forests[]={
    {0x845b1ddbu,0x7a44f0a524e30890ull,0x935b84b7db428fe9ull,9,477,3,
        {2712963596u,1941026589u,1394687182u}},
    {0xcdc194a5u,0xe9206c1404374d35ull,0xd83e805d757882c0ull,4,206,1,
        {2388174875u}}
};

template<class Frame>
const Edition* Eligible(const Frame& frame,std::uint32_t digest,std::uint64_t snapshot)
{
    if (frame.Version!=3 || frame.Seed!=204 || frame.Digest!=digest ||
        frame.Snapshot!=snapshot) return nullptr;
    for (const auto& f:Forests)
        if (digest==f.Digest && frame.Expected==f.Receipt && frame.Snapshot==f.Snapshot &&
            frame.Groups==f.Groups && frame.Parts==f.Parts) return &f;
    return nullptr;
}

// A replacement can only follow withdrawal. Never reset the high-water
// mark on same-world travel or a new census in the same subsystem.
struct Lease
{
    std::uint64_t Last{},Active{};
    bool Fresh(std::uint64_t source,std::uint64_t generation) const
    {
        return !Active && source>Last && generation>source;
    }
    bool Begin(std::uint64_t source,std::uint64_t generation)
    {
        if (!Fresh(source,generation)) return false;
        Last=Active=generation;
        return true;
    }
    bool End(std::uint64_t generation)
    {
        if (!generation || generation!=Active) return false;
        Active=0;
        return true;
    }
};

// Test the current resting location and any unfinished hop, not the
// immutable feed anchor. The upright rabbit cannot be under the new
// low roof, crossing its mouth, or standing in the wood behind it.
inline bool ClearInstallation(XY at,XY goal,XY out)
{
    double lo=0.,hi=1.;
    const auto intersects=[&](double a,double b,double left,double right)
    {
        if (std::abs(a-b)<1.e-9) return a>=left && a<=right;
        const double p=(left-a)/(b-a),q=(right-a)/(b-a);
        lo=std::max(lo,std::min(p,q));
        hi=std::min(hi,std::max(p,q));
        return lo<=hi;
    };
    const XY side{-out.Y,out.X};
    return !intersects(at.Dot(out),goal.Dot(out),-1.4,Threshold-.001) ||
           !intersects(at.Dot(side),goal.Dot(side),-.75,.75);
}

// Match one V6 proof to the live host mouth. The caller also verifies
// exact signed coordinates and the installed body, never just an ID.
template<class Den>
bool FitsBody(const Edition& f,const Mouth& m,const Den& den,
              std::uint64_t source,std::uint64_t generation,unsigned& mask)
{
    if (!source || generation<=source || den.SourceToken!=source || den.Token!=generation ||
        den.Receipt!=f.Receipt || !m.Id || den.Event!=m.Id || den.Tree!=m.TreeId || den.Key!=m.Key ||
        !std::isfinite(den.WidthM+den.HeightM+den.DepthM+den.TurnRadiusM) ||
        den.WidthM<.42 || den.HeightM<.44 || den.DepthM<.82 || den.TurnRadiusM<.23 ||
        Offer(2,f.Digest,m.TreeId,m.Key,m.X,m.Y,m.Z,m.OutX,m.OutY).Id!=m.Id) return false;
    for (unsigned i=0;i<f.Count;++i)
        if (m.Key==f.Keys[i] && !(mask&(1u<<i)))
        {
            mask|=1u<<i;
            return true;
        }
    return false;
}
}

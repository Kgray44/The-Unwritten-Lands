#pragma once
#include "CanopyLayer.h"
#include <bit>

namespace Verdant::Biosphere::Woodland::EventRights
{
// Fresh forest 3 preview only. One ordered list from the existing owner,
// including all complete entrance, approach, spoil and wood sweeps.
// The owner certifies external rights and supplies a new token whenever
// anything changes. A receipt detects different inputs, never grants them.
struct Part
{
    std::uint64_t Event;
    unsigned Form,Count,Ordinal;
    double X,Y,RadiusM,LowM,HighM;
};
struct Envelope
{
    unsigned Version,Seed,Producer,Digest;
    std::uint64_t Snapshot;
    unsigned Groups,Parts;
    std::uint64_t Expected;
};
struct Receipt
{
    std::uint64_t Value=14695981039346656037ull;
    void Word(std::uint64_t v){Value=(Value^v)*1099511628211ull;}
    void Scalar(double v){Word(std::bit_cast<std::uint64_t>(v));}
    void Disc(double x,double y,double r){Scalar(x);Scalar(y);Scalar(r);}
    void Append(const Part& p)
    {
        Word(p.Event);Word(p.Form);Word(p.Count);Word(p.Ordinal);
        Disc(p.X,p.Y,p.RadiusM);Scalar(p.LowM);Scalar(p.HighM);
    }
};

// The limits bound the whole preview, never truncate a group. Authorize
// the packet before any dependent Step. Reject the complete transaction
// on unknown coverage, changed claims, overlap or unsupported editions.
template<class Authorized>
inline bool Accept(const CanopyLayer& plan,std::uint64_t token,const World& w,const Canopy& trees,
                   const Envelope& frame,std::span<const Part> parts,bool ordinaryPair,const Authorized& external)
{
    if (!plan.BeforeGrowth(token,w,trees) || frame.Version!=3 || frame.Seed!=w.Field.Seed ||
        frame.Producer!=w.Producer || frame.Digest!=w.Digest || frame.Snapshot!=trees.Snapshot() ||
        !frame.Groups || frame.Groups>16 || frame.Parts!=parts.size() || frame.Parts>512 || !frame.Expected)
        return false;
    Receipt stamp;
    stamp.Word(frame.Version);stamp.Word(frame.Seed);stamp.Word(frame.Producer);stamp.Word(frame.Digest);
    stamp.Word(frame.Snapshot);stamp.Word(frame.Groups);stamp.Word(frame.Parts);
    unsigned groups=0;
    std::uint64_t previous=0;
    bool wood=false;
    for (std::size_t i=0;i<parts.size();)
    {
        const auto& first=parts[i];
        // Count comes from the complete V6 sweep. It varies even within a
        // form as the tilted pads cross the signed surface.
        const unsigned count=first.Count;
        if (first.Form!=454 && first.Form!=451 && first.Form!=452) return false;
        const bool log=first.Form!=454;
        if (!count || !first.Event || count>128 || i+count>parts.size() ||
            (wood && !log) || (wood==log && previous>=first.Event)) return false;
        if (log)
        {
            // These are V6's original 0x60 events. Do not accept a
            // second bearing for the same source stem or an Edge trial.
            if ((first.Event>>32)!=frame.Digest || ((first.Event>>24)&255)!=0x60) return false;
            for (std::size_t k=0;k<i;k+=parts[k].Count)
                if (parts[k].Form!=454 && (parts[k].Event&0xfffff)==(first.Event&0xfffff)) return false;
        }
        previous=first.Event;
        wood=log;
        ++groups;
        for (unsigned n=0;n<count;++n)
        {
            const auto& p=parts[i+n];
            if (p.Event!=first.Event || p.Form!=first.Form || p.Count!=count || p.Ordinal!=n ||
                !(p.RadiusM>0. && p.RadiusM<=3. && p.LowM<p.HighM) ||
                !std::isfinite(p.X+p.Y+p.LowM+p.HighM)) return false;
            stamp.Append(p);
            for (std::size_t k=0;k<i;++k)
            {
                const auto& other=parts[k];
                const double dx=other.X-p.X,dy=other.Y-p.Y,r=other.RadiusM+p.RadiusM;
                if (p.Event==other.Event || dx*dx+dy*dy<=r*r) return false;
            }
        }
        i+=count;
    }
    if (groups!=frame.Groups || stamp.Value!=frame.Expected) return false;
    for (auto& p:parts)
    {
        const std::optional<bool> right=external(p);
        if (!right || !*right || !plan.ClearEvent(token,p.X,p.Y,p.RadiusM,p.LowM,p.HighM,ordinaryPair).value_or(false))
            return false;
    }
    return plan.BeforeGrowth(token,w,trees);
}
}

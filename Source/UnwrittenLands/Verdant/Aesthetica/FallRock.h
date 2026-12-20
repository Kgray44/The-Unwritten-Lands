#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// Survey display only. Afterwash has no UV input. F4B Bedrock already
// carries the continuous, slope-projected rock graph. Draw a face once,
// in either slot 0 or slot 2. Never put this plan into Grid or Stage.
namespace Verdant::Aesthetica::FallRock
{
inline constexpr bool Bare(bool flooded,int sand,double zcm,int green,int blue)
{
    return !flooded && !sand && zcm>=710. && green-blue<=4;
}

using Index=std::uint32_t;
inline constexpr Index MaxNodes=420000,MaxCopies=24576,MaxMoved=49152;
// F4B uses 1-smoothstep(0,.0025,max(BankUV.x,BankUV.y)).
// Exactly representable in binary16 and safely below the .01 soak onset.
inline constexpr float Rim=21.f/8192.f;

struct Sample
{
    double Xcm,Ycm,Zcm,Nz;       // installed local position and smooth normal Z
    int Green,Blue,Sand;         // final linear G,B,A bytes
    bool Flooded;
};

struct Copy
{
    Index Original;
    float BankY;                 // slot 2 only. Set its BankX to zero.
};

struct Address
{
    int Section;
    Index First;                 // first *index*, same corner order
};

struct Partition
{
    std::vector<Index> Plain,Cliff;
    std::vector<Copy> Vertices;
    // Original first indices moved to slot 2, in emission order.
    std::vector<Index> Moved;

    // Resolve a Grid.Offset against the actual installed draw. Original
    // positions, source indices, water, Stage and bed cooks stay canonical.
    std::optional<Address> Locate(int first) const
    {
        if (first<0 || first%3 || Index(first)>=Plain.size()+Cliff.size()) return {};
        const Index key=Index(first);
        Index lo=0,hi=Index(Moved.size());
        while (lo<hi)
        {
            const Index mid=lo+(hi-lo)/2;
            if (Moved[mid]<key) lo=mid+1;
            else hi=mid;
        }
        if (lo<Moved.size() && Moved[lo]==key) return Address{2,3*lo};
        return Address{0,key-3*lo};
    }
};

// Call once on completed Survey::Grid data. Read(index) returns a Sample
// from the already packed vertex and Flooded array. No ground regeneration.
// Empty, over budget, stale or cancelled means no override.
template<class Read,class Keep>
std::optional<Partition> Build(Index count,std::span<const Index> input,const Read& read,const Keep& current)
{
    if (!count || count>MaxNodes || input.empty() || input.size()>6*count ||
        input.size()%3 || !current()) return {};
    struct Node
    {
        std::int16_t X,Y;
        bool Bare;
        std::uint8_t Ring;
        float BankY;
        Index Local;
    };
    std::vector<Node> nodes;
    nodes.reserve(count);
    for (Index i=0;i<count;++i)
    {
        if (!(i%4096) && !current()) return {};
        const Sample s=read(i);
        if (!(std::abs(s.Xcm)<=102400. && std::abs(s.Ycm)<=102400. &&
              std::isfinite(s.Zcm) && s.Nz>0. && s.Nz<=1. &&
              s.Green>=0 && s.Green<=255 && s.Blue>=0 && s.Blue<=255 &&
              s.Sand>=0 && s.Sand<=255)) return {};
        const auto x=std::int16_t(s.Xcm/100.),y=std::int16_t(s.Ycm/100.);
        if (100.*x!=s.Xcm || 100.*y!=s.Ycm) return {};
        // G-B <= 4/255 < .017 makes turf exactly zero even at a shared
        // interpolated rim. Reject the whole one-ring on mixed substrate.
        const bool bare=Bare(s.Flooded,s.Sand,s.Zcm,s.Green,s.Blue);
        const float gate=s.Nz>=.75 ? Rim : s.Nz<=.50 ? 0.f : Rim*float((s.Nz-.50)*4.);
        nodes.push_back({x,y,bare,0,gate,count});
    }

    // A regular vertex must have all six distinct incident roles. A
    // coarse fan, mixed face, wet edge or partial ring vetoes its centre.
    for (Index i=0;i<input.size();i+=3)
    {
        if (!(i%12288) && !current()) return {};
        const Index ia=input[i],ib=input[i+1],ic=input[i+2];
        if (ia>=count || ib>=count || ic>=count || ia==ib || ib==ic || ia==ic) return {};
        auto& a=nodes[ia];auto& b=nodes[ib];auto& c=nodes[ic];
        const int d=c.X-a.X;
        if (!a.Bare || !b.Bare || !c.Bare || (d!=1 && d!=-1) ||
            b.X!=a.X || c.Y!=a.Y || b.Y-a.Y!=d)
        {
            a.Ring=b.Ring=c.Ring=128;
            continue;
        }
        const int shift=d==1 ? 0 : 3;
        if ((a.Ring&(1<<shift)) || (b.Ring&(2<<shift)) || (c.Ring&(4<<shift))) return {};
        a.Ring|=std::uint8_t(1<<shift);
        b.Ring|=std::uint8_t(2<<shift);
        c.Ring|=std::uint8_t(4<<shift);
    }

    Partition out;
    const auto active=[&](Index i){return nodes[i].Ring==63 && nodes[i].BankY<.0025f;};
    for (Index i=0;i<input.size();i+=3)
    {
        if (!(i%12288) && !current()) return {};
        if (!active(input[i]) && !active(input[i+1]) && !active(input[i+2])) continue;
        if (out.Moved.size()>=MaxMoved) return {};
        out.Moved.push_back(i);
        for (Index j=i;j<i+3;++j)
        {
            const Index id=input[j];
            auto& v=nodes[id];
            if (v.Local==count)
            {
                if (out.Vertices.size()>=MaxCopies) return {};
                v.Local=Index(out.Vertices.size());
                out.Vertices.push_back({id,active(id) ? v.BankY : Rim});
            }
            out.Cliff.push_back(v.Local);
        }
    }
    if (out.Moved.empty() || out.Cliff.size()==input.size() || !current()) return {};
    out.Plain.reserve(input.size()-out.Cliff.size());
    Index from=0;
    for (const Index first:out.Moved)
    {
        out.Plain.insert(out.Plain.end(),input.begin()+from,input.begin()+first);
        from=first+3;
    }
    out.Plain.insert(out.Plain.end(),input.begin()+from,input.end());
    if (!current()) return {};
    return out;
}
}

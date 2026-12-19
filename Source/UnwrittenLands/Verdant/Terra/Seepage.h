#pragma once
#include "Corries.h"

namespace Terra::Valley::Seepage
{
// A fresh ecological producer. Height digest, single-receiver drainage,
// signed stream, substrate, shore and all stock rock support stay exact.
// Never reinterpret a saved Drumlins or Corries stand using this field.
inline constexpr Coast::U32 Producer=0x54530112u;
inline constexpr Coast::U32 DrumlinsStamp=0x1f1d6ebau,CorriesStamp=0xaa577d69u;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Radius==Half && f.Relief==84. && producer==Producer &&
           ((f.Seed==204 && digest==Uplands::Woodland.Terrain.Digest) ||
            (f.Seed==232 && digest==Corries::Signature));
}

// Distinguish the new field from a relabelled 4 m control. Composite
// cache identity still includes producer, seed, height and world GUID.
inline Coast::U32 FieldStamp(const World& w)
{
    if (!w.Valid()) return 0;
    auto stamp=Coast::Scramble(w.Producer^w.Digest);
    for (const auto& n:w.Nodes)
    {
        if (!(n.Moisture>=0.f && n.Moisture<=1.f)) return 0;
        stamp=Coast::Scramble(stamp^Coast::U32(n.Moisture*4096.+.5));
    }
    return stamp;
}

namespace Soil
{
// Area describes a flux through one mesh edge. Long-term soil dampness
// also reaches adjacent pores. Redistribute only the draw contribution,
// exchanging equal and opposite integer amounts on a frozen stencil.
// These values are habitat indices. There is no liquid store or debit.
struct Sample
{
    int Input=0,Value=0,Delta=0;
    unsigned char Access=0,Edges[4]{};
};
static constexpr int Directions[]={1,Width,Width-1,Width+1};
inline bool Spread(World& w)
{
    using Coast::Ramp;
    if (!w.Valid()) return false;
    constexpr int unit=65536;
    std::array<int,129> draw{};
    for(int i=1;i<=128;++i)
        draw[i]=int(std::round(unit*Ramp(4.,11.,std::log2(double(i*Step*Step)))));
    std::vector<Sample> soil(Count);
    for(int k=0;k<Count;++k)
    {
        const auto& n=w.Nodes[k];
        if (n.Cm<=200 || n.CoastM<=20. || n.ChannelM<=20.) continue;
        auto& s=soil[k];
        const double gate=Ramp(20.,36.,std::min(n.CoastM,n.ChannelM))*Ramp(200.,600.,n.Cm);
        const double cover=Ramp(.05,.70,n.Soil)*(1.-Ramp(.26,.8,n.Bedrock));
        s.Access=static_cast<unsigned char>(std::round(48.*gate*cover));
        s.Input=s.Value=draw[std::clamp(n.AreaM2/(Step*Step),1,128)];
    }
    // Suppress exchange across scarps. Diagonals require soil on both
    // intervening neighbours, so a corner cannot bypass a protected bank.
    for(int k=Width+1;k<Count-Width-1;++k)
    {
        auto& a=soil[k];
        if (!a.Access) continue;
        for(int d=0;d<4;++d)
        {
            const int off=Directions[d];
            int c=std::min(a.Access,soil[k+off].Access);
            if (d>=2) c=std::min({c,int(soil[k+Width].Access),int(soil[k+off-Width].Access)})/3;
            const int rise=std::abs(w.Nodes[k].Cm-w.Nodes[k+off].Cm);
            const int drop=std::max(0,rise-(d<2?72:102));
            a.Edges[d]=static_cast<unsigned char>(c*108/(108+drop));
        }
    }
    // At most 4*(48+16)/256 leaves a node in a pass. The update is
    // bounded by the neighbourhood and independent of traversal order.
    for(int pass=0;pass<4;++pass)
    {
        for(int k=Width+1;k<Count-Width-1;++k)
        {
            auto& a=soil[k];
            if (!a.Access) continue;
            for(int d=0;d<4;++d)
            {
                auto& b=soil[k+Directions[d]];
                const int flux=(a.Value-b.Value)*a.Edges[d]/256;
                a.Delta-=flux;
                b.Delta+=flux;
            }
        }
        for(auto& s:soil){s.Value+=s.Delta;s.Delta=0;}
    }
    std::int64_t balance=0;
    for(int k=0;k<Count;++k)
    {
        const auto& s=soil[k];
        if (s.Input==s.Value) continue;
        if (!s.Access || s.Value<0 || s.Value>unit) return false;
        balance+=s.Value-s.Input;
        auto& m=w.Nodes[k].Moisture;
        m=float(std::clamp(m+.34*(s.Value-s.Input)/unit,0.,1.));
    }
    w.Cost.ScratchBytes=std::max(w.Cost.ScratchBytes,soil.capacity()*sizeof(Sample)+sizeof(draw));
    return !balance;
}
}

inline World Generate(const Coast::Field& f)
{
    if ((f.Seed!=204 && f.Seed!=232) || f.Radius!=Half || f.Relief!=84.) return {};
    auto w=f.Seed==204?Drumlins::Generate(f):Corries::Generate(f);
    if (!w.Valid() || !Matches(f,Recipe,Producer,w.Digest) ||
        w.Producer!=(f.Seed==204?Drumlins::Producer:Corries::Producer) || !Soil::Spread(w)) return {};
    w.Producer=Producer;
    return w;
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                             const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest) || FieldStamp(w)!=(f.Seed==204?DrumlinsStamp:CorriesStamp)) return {};
    const auto& control=f.Seed==204?Uplands::Woodland:Corries::Reference;
    if (w.Course.Count!=control.Terrain.CoursePoints || r.Count!=control.Terrain.FittedPoints ||
        !std::isfinite(q.Rate) || std::abs(q.Rate-control.Terrain.OutletM3s)>.00002) return {};
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    for (double supply:q.Supply) if (!(supply>0. && supply<=q.Rate)) return {};
    return Crags::Check::Aligned(w.Digest,f,version,w,r,q,control);
}
}

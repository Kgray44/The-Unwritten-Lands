#pragma once
#include "Storm.h"

namespace Terra::Valley::Corries
{
inline constexpr Coast::U32 Producer=0x54530110u;
inline constexpr Coast::U32 Signature=0x996ef6ceu;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==232 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}

// The source basin and the actual supported SM_BoulderFit contacts.
// Reference only. Never place from these poses or substitute older trees.
inline constexpr Uplands::Study Reference={
    {232,0x4a53f14eu,56,154,720,63200,.514678275},3,{{
        {83.799777737,-50.191623831,-.218986135,.975727971,1.498317135,.990094299,5.743588318},
        {89.874581289,-53.620940350,-.427517514,.904007066,1.454046981,1.107749226,4.906910851},
        {140.520984988,-51.119806079,-.179384078,-.983779118,1.705758155,1.210876295,.953321109}
    }}
};
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest) || !w.Valid() ||
        w.Course.Count!=Reference.Terrain.CoursePoints || r.Count!=Reference.Terrain.FittedPoints ||
        !std::isfinite(q.Rate) || std::abs(q.Rate-Reference.Terrain.OutletM3s)>.00002) return {};
    // Validate the creek indices before the common guard samples them.
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    for (double supply:q.Supply) if (!(supply>0. && supply<=q.Rate)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q,Reference);
}

namespace RF=Crags::Rockfall;
namespace Ice
{
// Splay glacial headwalls around actual descending draws. The long
// side of each hollow faces uphill. The steeper cross-wall inherits
// the local oblique joint direction. All distances are island metres.
inline void Hollows(const World& w,RF::Land& land)
{
    using Coast::Ramp;
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (a.Cm<850 || a.CoastM<22. || a.ChannelM<32. || std::max(std::abs(X(k)),std::abs(Y(k)))>Half-6*Step) continue;
        if (s.Locked || s.Next<0 || s.Grade<.29 || a.AreaM2<48) continue;
        const int down=a.Receiver;
        const double x=X(k),y=Y(k),dx=X(down)-x,dy=Y(down)-y;
        const double inv=1./std::hypot(dx,dy);
        const double along=Ramp(5.,9.,std::log2(double(a.AreaM2)));
        const double bend=w.Field.Noise(x,y,52.,18011);
        const double flank=.24*bend;
        const double power=Ramp(.29,.96,s.Grade)*(.09+.91*along);
        const double span=5.+6.*along+2.*bend;
        for (int j=-6;j<=6;++j)
        for (int i=-6;i<=6;++i)
        {
            const double u=Step*(dx*i+dy*j)*inv,v=Step*(dy*i-dx*j)*inv;
            const double lateral=(v+flank*u)/span;
            const double length=(u+7.)/(u< -7.?15.:11.);
            const double d=length*length+lateral*lateral;
            if (d>=1.) continue;
            auto& cell=land[k+i+Width*j];
            cell.Flow=std::max(cell.Flow,power*(1.-Ramp(.06,1.,d)));
        }
    }
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        if (s.Locked || s.Next<0) continue;
        const auto& a=w.Nodes[k];
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const double inland=Ramp(22.,45.,a.CoastM)*Ramp(11.,22.,z)*Ramp(30.,46.,a.ChannelM);
        const double warp=w.Field.Noise(x,y,28.,18012);
        const double joint=x+.32*y-.17*z+4.9*warp;
        const double fracture=1.-Ramp(.04,.48,std::abs(w.Field.Noise(joint,.37*y,17.,18013)));
        const double dip=(z-.118*y+.09*x+1.9*warp)/14.7;
        const double part=dip-std::floor(dip);
        const double recess=Ramp(.09,.39,part)*(1.-Ramp(.58,.91,part));
        const double flank=Ramp(.24,.77,s.Grade)*(.31+.69*fracture);
        const double resistance=1.45-a.Hardness;
        const double pluck=(2.2*flank+14.*s.Flow*s.Flow)*(.13+.79*fracture+.46*recess);
        s.Loss=int(std::round(100.*inland*resistance*pluck));
    }
}

inline double Headwall(const Coast::Field& f,const Drumlins::Layout& layout,
                       const Node& site,const RF::Slope& s,int k)
{
    return Spurs::Ice::Structure(f,layout,site,s,k)-.01*s.Loss;
}
}

// The next storm can undermine a prior slide. Limit its erosion
// before allocating a single parcel. Only tighten capacities, so all
// downstream drainage and repose reservations remain conservative.
inline void KeepToes(const World& w,RF::Land& land)
{
    for (int k=0;k<Count;++k)
    {
        if (w.Nodes[k].Cm<=0 || w.Nodes[k].TalusM<=0.f) continue;
        // Shrinking one permissible loss never consumes room elsewhere.
        int cap=0;
        for (int d:RF::Edges) cap=std::max(cap,land[k+d].Loss);
        if (!cap || Till::Drift::Supported(w,land,k,0)) continue;
        int original[6]{};
        for (int i=0;i<6;++i) original[i]=land[k+RF::Edges[i]].Loss;
        const auto apply=[&](int n){
            for (int i=0;i<6;++i) land[k+RF::Edges[i]].Loss=std::min(n,original[i]);
        };
        int low=0;
        while (cap>low+1)
        {
            const int test=(low+cap)/2;
            apply(test);
            if (Till::Drift::Supported(w,land,k,0)) low=test;
            else cap=test;
        }
        apply(low);
    }
}

inline World Generate(const Coast::Field& f)
{
    if (f.Seed!=232 || f.Radius!=Half || f.Relief!=84.) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Producer!=Drumlins::Producer || w.Digest!=Reference.Terrain.Digest) return {};
    // Finish shaping the bedrock before distributing any loose material.
    RF::Land land(Count);
    RF::Reserve(w,land);
    Ice::Hollows(w,land);
    if (!Spurs::Ice::Shape(w,land,Ice::Headwall)) return {};
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    RF::Weather(w,land);
    Till::Drift::Settle(w,land);
    if (!Till::Drift::Outwash(w,land) || !RF::Rebuild(w,land)) return {};
    land.assign(Count,{});
    Shore::Platform::Plan(w,land);
    KeepToes(w,land);
    Till::Drift::Settle(w,land);
    if (!RF::Rebuild(w,land)) return {};
    land.assign(Count,{});
    Storm::Survey out;
    out.Laid.resize(Count);
    {
        std::vector<Storm::Beach::Wind> waves(Count);
        Storm::Beach::Study(w,land,waves);
        KeepToes(w,land);
        Storm::Beach::Transport(w,land,waves,out);
    }
    if (!out.Cut || out.Cut!=out.Source.Depth() || !RF::Rebuild(w,land) || w.Digest!=Signature) return {};
    w.Cost.ScratchBytes+=out.Laid.capacity()*sizeof(Storm::Bed);
    w.Producer=Producer;
    return w;
}
}

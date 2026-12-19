#pragma once
#include "Couloirs.h"

namespace Terra::Valley::Tors
{
// A new island only. No population, camera or streaming state enters
// the ice fracture, debris runout or terrain-detail selection.
inline constexpr Coast::U32 Producer=0x54530114u;
inline constexpr Coast::U32 Signature=0x04c24188u;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==204 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest) || !w.Valid() ||
        w.Course.Count!=Uplands::Woodland.Terrain.CoursePoints) return {};
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;
struct Ledger
{
    Couloirs::Ledger Melt{};
    int CutCm=0,TalusCm=0,FinesCm=0;
};

namespace Ice
{
// Wear the convex shoulders of the older channel system. The 8 m
// stencil measures protrusion above both flanks. Glacial polish is
// strongest on the stoss side. Lee joints let out deeper scallops.
// A hard rib between joints remains proud of the adjacent cleavages.
inline void Pluck(const World& w,RF::Land& land)
{
    using Coast::Ramp;
    const auto& f=w.Field;
    const double strike=Drumlins::Describe(f.Seed).Strike;
    for (int k=0;k<Count;++k)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (s.Locked || s.Next<0 || std::max(std::abs(X(k)),std::abs(Y(k)))>Half-3*Step) continue;
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const double high=Ramp(7.,16.,z)*Ramp(16.,31.,a.CoastM)*Ramp(27.,39.,a.ChannelM);
        if (high==0.) continue;
        const auto h=[&](int d){return .01*(w.HeightCm(k+d)-a.Cm);};
        const double convex=std::max({0.,-h(2)-h(-2),-h(2*Width)-h(-2*Width),
            -.5*(h(2+2*Width)+h(-2-2*Width)),-.5*(h(2-2*Width)+h(2*Width-2))});
        const double prow=Ramp(.25,5.8,convex);
        const double lee=Ramp(-.44,.63,(h(-1)-h(1)+strike*(h(-Width)-h(Width)))/8.);
        const double fold=f.Noise(x+.32*y,y,31.,18350);
        const double joint=x+.32*y-.17*z+3.6*fold;
        const double section=z-.118*y+.09*x+1.4*fold;
        const double crack=1.-Ramp(.05,.41,std::abs(f.Noise(joint,.38*section,12.,18351)));
        const double ledge=Ramp(-.42,.56,f.Noise(joint*.5,section,8.6,18352));
        const double steep=Ramp(.27,1.05,s.Grade);
        const double wear=prow*(.23+.68*(1.-lee))+.13*s.Flow;
        const double split=steep*(.39+.83*lee)*(.29+1.04*ledge)*(.21+.92*crack);
        const double bare=(1.-Ramp(.01,.31,a.TalusM))*(1.30-.59*a.Hardness);
        const double request=high*bare*steep*(wear+split);
        s.Loss=std::min(int(std::round(100.*request/std::hypot(1.,request/2.1))),
            int(.65*(a.Cm-w.HeightCm(s.Next)-1)));
        // Only accept a closed mass transfer down real mesh edges.
        // Repose capacity is subsequently clipped by Till::Settle.
        const double toe=1.-Ramp(.24,.62,s.Grade);
        const double room=.23+.68*Ramp(-.62,.44,f.Noise(x,y,16.,18353));
        if (s.Loss<4) s.Space=int(std::round(100.*high*toe*room*(1.-.76*s.Flow)));
    }
    // A new notch cannot undercut older scree. Preserve every
    // incident face if its complete worst-case cut could do so.
    for (int k=0;k<Count;++k)
    {
        if (w.Nodes[k].Cm<=0 || w.Nodes[k].TalusM<=0.f || Till::Drift::Supported(w,land,k,0)) continue;
        for (const int d:RF::Edges) land[k+d].Loss=0;
    }
    for (int k=0;k<Count;++k)
    {
        const auto& s=land[k];
        if (s.Next<0) continue;
        auto& next=land[s.Next];
        next.Space=std::min(next.Space,w.Nodes[k].Cm-w.Nodes[s.Next].Cm-1-s.Loss);
    }
}
}

inline World Generate(const Coast::Field& f,Ledger* out=nullptr)
{
    if (out) *out={};
    Ledger sum;
    auto w=Couloirs::Generate(f,&sum.Melt);
    if (!w.Valid()) return {};
    RF::Land land(Count);
    RF::Reserve(w,land);
    RF::Draws(w,land);
    Ice::Pluck(w,land);
    Till::Drift::Settle(w,land);
    for (const auto& s:land)
    {
        sum.CutCm+=s.Removed;
        sum.TalusCm+=s.Blocks;
        sum.FinesCm+=s.Deposit-s.Blocks;
    }
    if (!sum.TalusCm || sum.CutCm!=sum.TalusCm+sum.FinesCm ||
        !RF::Rebuild(w,land) || w.Digest!=Signature) return {};
    w.Producer=Producer;
    if (out) *out=sum;
    return w;
}
}

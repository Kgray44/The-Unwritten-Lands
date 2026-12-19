#pragma once
#include "Tors.h"

namespace Terra::Valley::Aretes
{
inline constexpr Coast::U32 Producer=0x54530116u;
inline constexpr Coast::U32 Signature=0xcdc194a5u;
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
namespace Ice
{
// Interlocking glacial shoulders on a fractured upland. Compute the
// rock mass before sediment routing. The long axis inherits ice flow,
// the shorter lee ends follow the bed joint. The lobes taper towards
// low ground, the sea and the boundary of the live watershed.
inline double Shoulder(const Coast::Field& f,const Drumlins::Layout& ice,
                       const Node& n,const RF::Slope& slope,int k)
{
    using Coast::Ramp;
    const double x=X(k),y=Y(k),z=.01*n.Cm;
    const double old=Spurs::Ice::Structure(f,ice,n,slope,k);
    const double high=Ramp(6.,17.,z)*Ramp(13.,28.,n.CoastM)*Ramp(26.,39.,n.ChannelM);
    if (!high) return old;
    const double warp=f.Noise(x,y,43.,18401);
    const double fold=f.Noise(x+.32*y,y,82.,18402);
    const double u=x+ice.Strike*y+7.*warp;
    const double v=y-ice.Strike*x+9.*fold;
    const double joint=x+.32*y-.17*z+6.*fold+4.*warp;
    // Distance to staggered ice-scoured spurs. Smooth upstream nose,
    // short lee shoulder. Take the union, keeping the saddles between.
    const int col=int(std::floor(u/44.)),row=int(std::floor(v/31.));
    double rock=0.;
    for (int j=row-1;j<=row+1;++j)
    for (int i=col-1;i<=col+1;++i)
    {
        const auto unit=[&](int salt){return Coast::Unit(f.Seed,i,j,salt);};
        const double a=u-44.*(i+.15+.70*unit(18403));
        const double b=v-31.*(j+.24+.52*unit(18404));
        const double along=a/(a<0.?31.+10.*unit(18405):14.+9.*unit(18406));
        const double across=(b+.26*a*(unit(18407)-.5))/(11.+8.*unit(18408));
        const double r=along*along+across*across;
        if (r>=1.) continue;
        const double lobe=(1.-r)*(1.-r)*(.64+.49*unit(18409));
        rock=std::max(rock,lobe);
    }
    const double split=std::abs(f.Noise(joint,.33*v,17.,18410));
    const double throat=1.-Ramp(.025,.36,split);
    const double gully=Ramp(4.5,9.5,std::log2(double(n.AreaM2)));
    const double mass=Ramp(.09,.74,slope.Grade)*.66+.34;
    const double hard=.65+.66*n.Hardness;
    const double ridge=hard*17.*(rock-.24)-throat*(3.8+2.9*gully);
    return old*(1.-.32*high)+high*mass*ridge;
}
// Soften the windward shoulder of the ice-cut rock before releasing
// debris. Symmetric edge exchange conserves the sum over the free
// stencil. It cannot take mass through a divide or a locked coast.
inline bool Form(World& w,RF::Land& land)
{
    const auto ice=Drumlins::Describe(w.Field.Seed);
    std::vector<double> surface(Count);
    for (int k=0;k<Count;++k)
        if (!land[k].Locked)
            surface[k]=.01*w.HeightCm(k)+Shoulder(w.Field,ice,w.Nodes[k],land[k],k);
    {
        // Release the exchange buffer before allocating the routing grid.
        std::vector<double> move(Count);
        for (int pass=0;pass<2;++pass)
        {
            if (pass) std::fill(move.begin(),move.end(),0.);
            for (int k=0;k<Count;++k)
            {
                if (land[k].Locked) continue;
                for (int d:{1,Width,Width+1,Width-1})
                {
                    if (land[k+d].Locked) continue;
                    const double diff=surface[k+d]-surface[k];
                    const double around=d==1 || d==Width?.147:.057;
                    const double wind=(d==1?-diff:ice.Strike*diff);
                    const double exchange=around*diff*(1.-.55*Coast::Ramp(2.,7.,wind));
                    move[k]+=exchange;move[k+d]-=exchange;
                }
            }
            for (int k=0;k<Count;++k) surface[k]+=move[k];
        }
    }
    return Spurs::Ice::Shape(w,land,[&](const auto&,const auto&,const Node& a,const auto&,int k){
        return surface[k]-.01*a.Cm;
    });
}
}

inline World Generate(const Coast::Field& f,Tors::Ledger* out=nullptr)
{
    if (out) *out={};
    if (f.Seed!=204 || f.Relief!=84. || f.Radius!=Half) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Digest!=0x845b1ddbu) return {};
    RF::Land land(Count);
    RF::Reserve(w,land);
    if (!Ice::Form(w,land)) return {};
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    RF::Weather(w,land);
    Till::Drift::Settle(w,land);
    Tors::Ledger sum;
    if (!Couloirs::Melt::Carry(w,land,sum.Melt) || !Till::Drift::Outwash(w,land) ||
        !RF::Rebuild(w,land,sum.Melt.ExportCm)) return {};
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    Tors::Ice::Pluck(w,land);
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

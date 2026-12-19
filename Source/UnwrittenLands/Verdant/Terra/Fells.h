#pragma once
#include "Cuesta.h"

namespace Terra::Valley::Fells
{
// Fresh 4 m study. Build the mountain mass before mobilising any till.
inline constexpr Coast::U32 Producer=0x5453011bu;
inline constexpr Coast::U32 Signature=0x359cb47du;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return producer==Producer && digest==Signature &&
        Aretes::Matches(f,version,Aretes::Producer,Aretes::Signature);
}

// Inspect only this newly generated coarse surface after stock fitting
// with fresh obstacles and before extending the tidal tail.
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                             const Coast::Rill& r,const Coast::Discharge& q)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return {};
#endif
    const auto& control=Uplands::Woodland.Terrain;
    if (!Matches(f,version,w.Producer,w.Digest) || !w.Valid() ||
        w.Course.Count!=control.CoursePoints || r.Count!=control.FittedPoints ||
        q.Supply.size()!=size_t(control.Sections) || !(std::abs(q.Rate-control.OutletM3s)<.00002)) return {};
    for (int i=0;i<w.Course.Count;++i)
        if (w.Course.Points[i].Index<0 || w.Course.Points[i].Index>=Count) return {};
    for (double supply:q.Supply) if (!(supply>0. && supply<=q.Rate)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;
struct Ledger
{
    Couloirs::Ledger Melt{};
    int CutCm=0,TalusCm=0,FinesCm=0,ExportCm=0;
};
namespace Ice
{
// Staggered crags along the ice divide. A long stoss face rises to
// the crest. Plucking steepens the shorter lee and opens spillways
// where an oblique joint meets convergent terrain.
inline double Mass(const Coast::Field& f,const Drumlins::Layout& ice,const Node& a,
                   const RF::Slope& s,int k)
{
    using Coast::Ramp;
    const double x=X(k),y=Y(k),z=.01*a.Cm;
    const double high=Ramp(15.,26.,z)*Ramp(16.,34.,a.CoastM)*Ramp(27.,42.,a.ChannelM);
    if (high<=0.) return 0.;
    const double fold=f.Noise(x+.32*y,y,66.,18800);
    const double warp=f.Noise(x,y,48.,18801);
    const double u=x+ice.Strike*y+12.*warp;
    const double v=y-ice.Strike*x+16.*fold;
    const double split=x+.32*y-.17*z+8.*warp;
    const double joint=std::abs(f.Noise(split,.36*v,22.,18802));
    const double flow=Ramp(5.,10.,std::log2(double(a.AreaM2)));
    const double spill=(1.-Ramp(.04,.44,joint))*(.65+.63*flow);
    const double core=Ramp(.13,.76,s.Grade)*.48+.52;
    const int col=int(std::floor(u/63.)),row=int(std::floor(v/47.));
    double rock=0.;
    for (int j=row-1;j<=row+1;++j)
    for (int i=col-1;i<=col+1;++i)
    {
        const auto unit=[&](int salt){return Coast::Unit(f.Seed,i,j,salt);};
        const double run=u-63.*(i+.1+.8*unit(18803));
        const double cross=v-47.*(j+.2+.6*unit(18804));
        const double p=run/(run<0.?43.+11.*unit(18805):16.+14.*unit(18806));
        const double q=(cross+.48*run*(unit(18807)-.5))/(13.+15.*unit(18808));
        const double r=std::hypot(p,q);
        if (r>=1.) continue;
        rock=std::max(rock,(1.-Ramp(.08,1.,r))*(.58+.55*unit(18809)));
    }
    const double rib=14.*(.64+.65*a.Hardness)*rock;
    // Ice also scours narrow hanging valleys across the joint
    // family, leaving a steep lee spur between tributaries.
    const double across=v+.16*u+4.*warp;
    const int zone=int(std::floor(across/26.));
    double channel=0.;
    for (int j=zone-1;j<=zone+1;++j)
    {
        const double middle=26.*(j+.15+.70*Coast::Unit(f.Seed,j,0,18811));
        const double distance=std::abs(across-middle);
        const double half=7.+4.*Coast::Unit(f.Seed,j,0,18812);
        const double wear=1.-Ramp(.12*half,half,distance);
        channel=std::max(channel,wear);
    }
    return high*core*(rib-1.9-5.*spill+14.*(.38-channel));
}

// Bound excavation by the neighbouring downhill exits. Keep a
// fraction of each natural rise instead of leaving a low ridge
// perched in front of an isolated pocket.
inline bool Spill(const World& w,RF::Land& land,Ledger& sum)
{
    using Coast::Ramp;
    Tors::Ice::Pluck(w,land);
    std::vector<int> order;
    order.reserve(Count);
    for (int k=0;k<Count;++k) if (w.Nodes[k].Cm>0) order.push_back(k);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        const int delta=w.Nodes[a].Cm-w.Nodes[b].Cm;
        return delta<0 || (delta==0 && a<b);
    });
    // Track two fractions of one downhill slide. A negative slot
    // marks a parcel path that could reach the signed water course.
    struct Load {int Gravel=0,Fines=0;};
    std::vector<Load> load(Count);
    for (int k:order)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (s.Next<0) return false;
        if (s.Basin || land[s.Next].Basin || a.ChannelM<=10. || load[s.Next].Gravel<0)
        {
            load[k].Gravel=-1;
            s.Loss=s.Space=0;
        }
        if (s.Locked || load[k].Gravel<0) continue;
        const int cut=Cuesta::Beds::Retreat(w,k,s);
        const double high=Ramp(10.,22.,.01*a.Cm);
        const double degree=.24+.57*high;
        s.Loss=std::max(s.Loss,int(cut*high));
        for (int d:RF::Edges)
        {
            const int fall=a.Cm-w.Nodes[k+d].Cm;
            if (fall>0)
                s.Loss=std::min(s.Loss,18+int(degree*fall));
        }
        // A fresh cut can release unstable inherited cover. Remove
        // the whole loose thickness before splitting it into loads.
        const int cover=Cuesta::Beds::StripCm(a);
        if (cover>s.Loss && cover<a.Cm-w.Nodes[s.Next].Cm && cover<=a.Cm-650 &&
            !Till::Drift::Supported(w,land,k,-s.Loss)) s.Loss=cover;
        s.Space=std::max(s.Space,int(137.*high*(1.-Ramp(.23,.62,s.Grade))*(1.-.81*s.Flow)));
    }
    Cuesta::Beds::Brace(w,land);
    // Even worst-case settlement at the lower end of an edge must
    // leave an outlet. Removed parcels cannot settle at their source.
    for (int k:order)
    {
        auto& s=land[k];
        auto& lower=land[s.Next];
        const int drop=w.Nodes[k].Cm-w.Nodes[s.Next].Cm-s.Loss;
        if (drop<=0) return false;
        lower.Space=std::min(lower.Space,drop-1);
        if (s.Loss || s.Locked) s.Space=0;
    }
    for (auto it=order.rbegin();it!=order.rend();++it)
    {
        const int k=*it;
        auto& left=load[k];
        if (left.Gravel<0) continue;
        auto& s=land[k];
        s.Removed=s.Loss;
        sum.CutCm+=s.Loss;
        const int blocks=std::min(s.Loss,Cuesta::Beds::StripCm(w.Nodes[k])+
            int(s.Loss*(.26+.49*w.Nodes[k].Hardness)));
        left.Gravel+=blocks;
        left.Fines+=s.Loss-blocks;
        if (!left.Gravel && !left.Fines) continue;
        int hi=std::min(s.Space,left.Gravel+left.Fines);
        while (s.Deposit<hi)
        {
            const int mid=(s.Deposit+hi+1)/2;
            if (Till::Drift::Supported(w,land,k,mid)) s.Deposit=mid;
            else hi=mid-1;
        }
        // Coarse fragments stop first. Only sheltered lower slopes
        // can retain the finer material passing between them.
        s.Blocks=std::min(s.Deposit,left.Gravel);
        s.Deposit=s.Blocks+int((s.Deposit-s.Blocks)*(1.-Ramp(.16,.51,s.Grade)));
        left.Gravel-=s.Blocks;
        left.Fines-=s.Deposit-s.Blocks;
        sum.TalusCm+=s.Blocks;
        sum.FinesCm+=s.Deposit-s.Blocks;
        if (w.Nodes[s.Next].Cm<=0) sum.ExportCm+=left.Gravel+left.Fines;
        else
        {
            auto& next=load[s.Next];
            if (next.Gravel<0) return false;
            next.Gravel+=left.Gravel;
            next.Fines+=left.Fines;
        }
    }
    return sum.TalusCm>0 && sum.CutCm==sum.TalusCm+sum.FinesCm+sum.ExportCm;
}

// Build the primary divide before local bed cutting and talus transport.
inline bool Form(World& w,RF::Land& land,Ledger& sum)
{
    RF::Reserve(w,land);
    if (!Aretes::Ice::Form(w,land)) return false;
    land.assign(Count,{});
    RF::Reserve(w,land);
    // The original outwash predates the uplift. Retain the runoff and
    // soil at its source cells. Even distant upland changes propagate
    // into the old stream through contributing area.
    struct Source {int K,Area;float Soil;};
    std::array<Source,85> apron;
    int slot=0;
    for (int y=-8;y<=8;y+=4)
    for (int x=-8;x<=56;x+=4)
    {
        const int k=Index(128+x/4,128+y/4);
        apron[slot++]={k,w.Nodes[k].AreaM2,w.Nodes[k].Soil};
    }
    if (!Spurs::Ice::Shape(w,land,Ice::Mass)) return false;
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    RF::Weather(w,land);
    Till::Drift::Settle(w,land);
    if (!Couloirs::Melt::Carry(w,land,sum.Melt)) return false;
    // Use that earlier supply but check every transfer against today's
    // floor. Restore current fields before rebuilding the watershed.
    const auto swapSupply=[&]{
        for (auto& a:apron)
        {
            std::swap(w.Nodes[a.K].Soil,a.Soil);
            std::swap(w.Nodes[a.K].AreaM2,a.Area);
        }
    };
    swapSupply();
    const bool moved=Till::Drift::Outwash(w,land);
    swapSupply();
    if (!moved || !RF::Rebuild(w,land,sum.Melt.ExportCm)) return false;
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    return true;
}
}

inline World Generate(const Coast::Field& f,Ledger* output=nullptr)
{
    if (output) *output={};
    if (f.Seed!=204 || f.Relief!=84. || f.Radius!=Half) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Digest!=0x845b1ddbu) return {};
    RF::Land land(Count);
    Ledger sum;
    if (!Ice::Form(w,land,sum)) return {};
    if (!Ice::Spill(w,land,sum) || !RF::Rebuild(w,land,sum.ExportCm)) return {};
    if (w.Digest!=Signature) return {};
    w.Producer=Producer;
    if (output) *output=sum;
    return w;
}
}

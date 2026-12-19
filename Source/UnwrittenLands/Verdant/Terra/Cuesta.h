#pragma once
#include "Aretes.h"

namespace Terra::Valley::Cuesta
{
// A separate 4 m island. Complete the signed ice, till and melt passes
// from seed before stripping weaker beds on its exposed slopes.
inline constexpr Coast::U32 Producer=0x54530119u;
inline constexpr Coast::U32 Signature=0x974c7610u;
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
    int CutCm=0,TalusCm=0,ExportCm=0,Outlets=0;
};

namespace Beds
{
// Retreat is measured vertically through a tilted section. Slow wear
// up a soft course leaves a tread below its short resistant riser.
// Fractures offset the contact along strike and notch both lithologies.
inline int Retreat(const World& w,int k,const RF::Slope& s)
{
    using Coast::Ramp;
    const auto& a=w.Nodes[k];
    const double x=X(k),y=Y(k),z=.01*a.Cm;
    const double inland=Ramp(6.5,11.,z)*Ramp(12.,24.,a.CoastM)*Ramp(26.,39.,a.ChannelM);
    const double outcrop=Ramp(.27,.68,s.Grade)*(.44+.56*Ramp(.18,.68,a.Bedrock));
    if (inland*outcrop<=0.) return 0;
    const auto& f=w.Field;
    const double joint=x+.32*y-.17*z;
    const double fold=f.Noise(joint,y,69.,18601);
    const double split=f.Noise(joint+3.*fold,.26*y,15.,18602);
    const double p=z-.118*y+.09*x+2.8*fold+1.3*split;
    const double unit=(p+2.1*f.Noise(.28*joint,p,18.,18603))/12.8;
    const double t=unit-std::floor(unit);
    const double bed=Ramp(.03,.66,t)*(1.-Ramp(.70,.94,t));
    const double slot=1.-Ramp(.025,.31,std::abs(split));
    const double width=1.+.27*f.Noise(joint,p,27.,18604);
    const double recess=width*(1.41-.63*a.Hardness)*3.72*bed;
    const double chute=slot*(.64+1.43*s.Flow);
    const double depth=inland*outcrop*(recess+chute);
    const int drop=a.Cm-w.Nodes[s.Next].Cm;
    return std::min({int(std::round(100.*depth)),84*(drop-1)/100,430,a.Cm-650});
}

// Count cover conservatively to 0.001 mm. At an integer centimetre
// take a final centimetre of matrix with the veneer. Direct ceil on
// centimetres stored as float metres can flip with contraction.
inline int StripCm(const Node& a)
{
    return a.TalusM>0.f ? 1+int(double(a.TalusM)*100.+.0001) : 0;
}

// Retaining even a thin old apron requires a stable outgoing cone.
// Withdraw the offending neighbour cuts. Each cut can be withdrawn
// once, including cuts that would have stripped their own apron.
inline void Brace(const World& w,RF::Land& land)
{
    std::vector<int> test;
    test.reserve(2*Count);
    const auto loose=[&](int k){
        return w.Nodes[k].Cm>0 && StripCm(w.Nodes[k])>land[k].Loss;
    };
    for (int k=0;k<Count;++k) if (loose(k)) test.push_back(k);
    while (!test.empty())
    {
        const int k=test.back();
        test.pop_back();
        if (Till::Drift::Supported(w,land,k,-land[k].Loss)) continue;
        for (int d:RF::Edges)
        {
            auto& n=land[k+d];
            // An uphill edge cannot be part of a steepest descent
            // inside any of the incident 45 or 90 degree sectors.
            if (!n.Loss || w.Nodes[k+d].Cm-n.Loss>=w.Nodes[k].Cm-land[k].Loss) continue;
            n.Loss=0;
            if (loose(k+d)) test.push_back(k+d);
        }
    }
}

inline bool Cut(const World& w,RF::Land& land,Ledger& totals)
{
    RF::Reserve(w,land);
    RF::Draws(w,land);
    std::vector<int> order;
    order.reserve(Count);
    for (int k=0;k<Count;++k) if (w.Nodes[k].Cm>0) order.push_back(k);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        return w.Nodes[a].Cm==w.Nodes[b].Cm?a<b:w.Nodes[a].Cm<w.Nodes[b].Cm;});
    // An erodible vertex must drain by real lower edges to the sea
    // without crossing the spring basin. Hold every locked height.
    std::vector<int> load(Count);
    for (int k:order)
    {
        auto& s=land[k];
        if (s.Next<0) return false;
        if (s.Basin || land[s.Next].Basin || w.Nodes[k].ChannelM<=10. || load[s.Next]<0)
            load[k]=-1;
        else if (!s.Locked) s.Loss=Retreat(w,k,s);
    }
    // Shed unsupported inherited debris into the same outgoing load.
    // Lower courses release first, exposing the next band uphill.
    for (int k:order)
    {
        auto& s=land[k];
        const auto& a=w.Nodes[k];
        if (s.Locked || load[k]<0 || StripCm(a)<=s.Loss ||
            Till::Drift::Supported(w,land,k,-s.Loss)) continue;
        const int loose=StripCm(a);
        if (loose<=430 && loose<=a.Cm-650 && loose<a.Cm-w.Nodes[s.Next].Cm)
            s.Loss=loose;
    }
    Brace(w,land);
    // Even if every incoming source retreats and no other toe rises,
    // a receiving shelf cannot impound water or exceed the repose slope.
    for (int k:order)
    {
        auto& s=land[k];
        s.Removed=s.Loss;
        if (s.Locked || s.Loss || s.Grade>=.62 || load[k]<0) continue;
        int hi=int(138.*(1.-Coast::Ramp(.25,.62,s.Grade))*(1.-.68*s.Flow));
        while (s.Space<hi)
        {
            const int mid=(hi+s.Space+1)/2;
            if (Till::Drift::Supported(w,land,k,mid)) s.Space=mid;
            else hi=mid-1;
        }
    }
    for (int k:order)
    {
        const auto& s=land[k];
        auto& n=land[s.Next];
        const int fall=w.Nodes[k].Cm-s.Loss-w.Nodes[s.Next].Cm;
        if (fall<=0) return false;
        n.Space=std::min(n.Space,fall-1);
    }
    // Coarse fragments stop at breaks of slope. Carry the remainder
    // as glacial wash to a measured outlet, independent of live water.
    for (auto it=order.rbegin();it!=order.rend();++it)
    {
        const int k=*it;
        auto& s=land[k];
        if (load[k]<0) continue;
        totals.CutCm+=s.Loss;
        load[k]+=s.Loss;
        if (!load[k]) continue;
        s.Blocks=s.Deposit=std::min(s.Space,(load[k]*2+1)/3);
        totals.TalusCm+=s.Blocks;
        load[k]-=s.Blocks;
        if (load[s.Next]<0) return false;
        if (w.Nodes[s.Next].Cm<=0)
        {
            if (!load[s.Next] && load[k]) ++totals.Outlets;
            totals.ExportCm+=load[k];
        }
        load[s.Next]+=load[k];
    }
    return totals.TalusCm>0 && totals.Outlets>0 && totals.CutCm==totals.TalusCm+totals.ExportCm;
}
}

inline World Generate(const Coast::Field& f,Ledger* output=nullptr)
{
    if (output) *output={};
    auto w=Aretes::Generate(f);
    if (!w.Valid() || !Aretes::Matches(f,Recipe,w.Producer,w.Digest)) return {};
    Ledger sum;
    RF::Land land(Count);
    if (!Beds::Cut(w,land,sum) || !RF::Rebuild(w,land,sum.ExportCm)) return {};
    if (w.Digest!=Signature) return {};
    w.Producer=Producer;
    if (output) *output=sum;
    return w;
}
}

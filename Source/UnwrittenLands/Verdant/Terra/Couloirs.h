#pragma once
#include "Till.h"

namespace Terra::Valley::Couloirs
{
// A longer glacial meltwater solve. Keep local rockfall and loose
// fragments separate from material carried out of the dry basin.
inline constexpr Coast::U32 Producer=0x5453010fu;
inline constexpr Coast::U32 Signature=0xf37093b4u;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==204 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    return Crags::Check::Aligned(Signature,f,version,w,r,q);
}

namespace RF=Crags::Rockfall;

struct Ledger
{
    int CutCm=0,FanCm=0,ExportCm=0,Outlets=0,Scars=0;
};
namespace Melt
{
inline bool Carry(const World& w,RF::Land& land,Ledger& totals)
{
    using Coast::Ramp;
    // Resolve every permitted path once from the ocean back to the
    // watershed. No flux through the spring catchment or live channel.
    std::vector<int> order;
    order.reserve(Count);
    std::vector<int> load(Count);
    for(int k=0;k<Count;++k)
        if(w.Nodes[k].Cm>0) order.push_back(k);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        if(w.Nodes[a].Cm!=w.Nodes[b].Cm) return w.Nodes[a].Cm<w.Nodes[b].Cm;
        return a<b;});
    for(int k:order)
    {
        const auto& s=land[k];
        const auto& a=w.Nodes[k];
        if(s.Basin || s.Next<0 || land[s.Next].Basin || a.ChannelM<=10. || load[s.Next]<0)
        {
            load[k]=-1;
            continue;
        }
        if (s.Locked || s.Loss<=s.Removed || s.Grade<.21 || a.Cm<800) continue;
        const int down=a.Receiver;
        const double along=std::log2(double(a.AreaM2));
        const double fall=.01*(a.Cm-w.Nodes[down].Cm)/std::hypot(X(down)-X(k),Y(down)-Y(k));
        const double power=Ramp(4.5,7.3,along)*Ramp(.21,.76,fall);
        const double gouge=Ramp(.37,.86,s.Grade);
        const double x=X(k),y=Y(k),z=.01*a.Cm;
        const double warp=w.Field.Noise(x,y,24.,17911);
        const double joint=x+.32*y-.17*z+2.1*warp;
        const double cleavage=1.-Ramp(.10,.49,std::abs(w.Field.Noise(joint,y*.23,13.,17912)));
        const double layer=(z-.118*y+.09*x+1.8*warp)/11.2;
        const double recess=Ramp(.03,.32,layer-std::floor(layer))*
            (1.-Ramp(.49,.84,layer-std::floor(layer)));
        const double flank=gouge*(.045+cleavage*(.095+.38*recess));
        const double strike=power*(.62+.42*cleavage)+flank;
        const double river=Ramp(26.,36.,a.ChannelM);
        const double inland=Ramp(8.,14.,z)*Ramp(15.,32.,a.CoastM);
        const double erodible=1.23-.51*a.Hardness;
        const double cover=Ramp(.15,.42,w.Nodes[k].TalusM);
        const double protection=Ramp(.012,.17,w.Nodes[k].SedimentM)*(1.-power);
        const double fraction=std::min(1.,inland*river*erodible*strike*(1.-.8*cover)*(1.-.81*protection));
        // Limit joint-scale notches compared with the four metre sample
        // spacing. A neighbouring band can separate several ledges.
        const double raw=fraction*(s.Loss-s.Removed);
        const int cm=int(std::round(raw/std::hypot(1.,raw/340.)));
        if (cm<4) continue;
        load[k]=cm;
        land[k].Removed+=cm;
        totals.CutCm+=cm;
        ++totals.Scars;
    }
    // A meltwater fan can receive fines in hollows left empty by
    // the coarse slide. Recompute room from actual, now frozen cuts.
    // Existing block deposits cannot be lifted out of repose.
    for (int k:order)
    {
        auto& s=land[k];
        s.Space=s.Deposit;
        if (s.Locked || s.Blocks || s.Grade>=.52 || w.Nodes[k].Cm<700) continue;
        const double flat=1.-Ramp(.12,.52,s.Grade);
        const double hollow=Ramp(-.04,.12,w.Nodes[k].Curvature);
        const double room=flat*(.26+.91*hollow)*(1.-Ramp(.60,.96,s.Flow));
        s.Space+=int(std::round(100.*room));
    }
    for (int k:order)
    {
        const auto& s=land[k];
        if (s.Next<0) continue;
        auto& n=land[s.Next];
        const int drop=w.Nodes[k].Cm-s.Removed+s.Deposit-w.Nodes[s.Next].Cm+n.Removed;
        if (drop<=n.Deposit) return false;
        n.Space=std::min(n.Space,drop-1);
    }
    for(auto p=order.rbegin();p!=order.rend();++p)
    {
        const int k=*p;
        if (load[k]<=0) continue;
        auto& s=land[k];
        const int next=s.Next;
        if (next<0 || load[next]<0 || w.Nodes[next].Cm>=w.Nodes[k].Cm) return false;
        if (s.Space>s.Deposit)
        {
            const double flat=1.-Ramp(.10,.55,s.Grade);
            const int cm=std::min(s.Space-s.Deposit,int(std::round(flat*.73*load[k])));
            s.Deposit+=cm;
            totals.FanCm+=cm;
            load[k]-=cm;
        }
        const auto& n=land[next];
        if(w.Nodes[k].Cm-s.Removed+s.Deposit<=w.Nodes[next].Cm-n.Removed+n.Space) return false;
        if(w.Nodes[next].Cm<=0)
        {
            totals.ExportCm+=load[k];
            if (!load[next] && load[k]) ++totals.Outlets;
        }
        load[next]+=load[k];
    }
    return totals.CutCm>0 && totals.CutCm==totals.FanCm+totals.ExportCm;
}
}
inline World Generate(const Coast::Field& f,Ledger* output=nullptr)
{
    if(output) *output={};
    if (f.Seed!=204 || f.Relief!=84. || f.Radius!=Half) return {};
    auto w=Drumlins::Generate(f);
    if (!w.Valid() || w.Digest!=0x845b1ddbu) return {};
    RF::Land land(Count);
    RF::Reserve(w,land);
    if (!Spurs::Ice::Carve(w,land)) return {};
    land.assign(Count,{});
    RF::Reserve(w,land);
    RF::Draws(w,land);
    RF::Weather(w,land);
    Till::Drift::Settle(w,land);
    Ledger totals;
    if (!Melt::Carry(w,land,totals) || !Till::Drift::Outwash(w,land) ||
        !RF::Rebuild(w,land,totals.ExportCm) || w.Digest!=Signature) return {};
    w.Producer=Producer;
    if(output) *output=totals;
    return w;
}
}

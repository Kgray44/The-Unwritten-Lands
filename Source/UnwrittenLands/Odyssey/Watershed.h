#pragma once
#include "Approach.h"
#include "../Verdant/Terra/ProvinceTransfer.h"

namespace Odyssey
{
struct Reach
{
    U64 Terrain{};
    int Arm=-1,Intake=-1,Return=-1;
    bool operator==(const Reach&) const=default;
};
struct Water
{
    Reach Site{};
    double GrossM{},MinDepthM=1.e6,OutletRunM{},MaxWidthM{},PoolDepthM{};
    int Segments{},FirstDry=-1,DryArm=-1,WidthSamples{};
    bool Connected{},ToSea{};
};
inline bool Downstream(const Land::Station& p,const Land::Station& q)
{
    return p.AlongM<q.AlongM && p.StageM>=q.StageM && p.DepthM>0. && q.DepthM>0.;
}

// Follows the exact section triangles to the modeled sea datum. FirstDry
// records a broken contact, including one between otherwise wet stations.
// Width is a level transect, not a lake label, dock or navigation proof.
inline Water Trace(const Ground& g,const Land::Landing::Approach& a,const std::atomic_bool& cancel)
{
    Water w{};
    if(!g.Valid() || a.Terrain!=g.Digest() || !g.Drop(a.Reach) || *g.Drop(a.Reach)!=a.Drop) return w;
    const auto line=g.Course(a.Reach);
    const int start=a.Drop.Upper-1,stop=a.Drop.Tail;
    if(start<0 || stop<=start || stop>=int(line.size()) || g.Mouth()<1) return w;
    w.Site={g.Digest(),a.Reach,start,stop};
    w.GrossM=line[start].StageM-line[stop].StageM;
    const auto follow=[&](int arm,int first,int last){
        const auto course=g.Course(arm);
        if(first<0 || last<first || last>=int(course.size())) return false;
        for(int i=first;i<last;++i)
        {
            if(cancel || ++w.Segments>4096) return false;
            const auto& p=course[i];const auto& q=course[i+1];
            if(!Downstream(p,q)) return false;
            const auto profile=Land::Sections::Trace(g,{p.X,p.Y,p.StageM},{q.X,q.Y,q.StageM});
            if(!profile || profile->MinimumM<=0.)
            {
                w.FirstDry=i;w.DryArm=arm;return false;
            }
            w.MinDepthM=std::min(w.MinDepthM,profile->MinimumM);
            if(arm==a.Reach && i==a.Drop.Pool)
            {
                const auto h=g.Face(p.X,p.Y);
                if(!h) return false;
                w.PoolDepthM=p.StageM-h->Height(p.X,p.Y);
            }
            if(arm!=a.Reach || i>=a.Drop.Pool)
            {
                w.OutletRunM+=profile->LengthM;
                if(const auto b=Land::Sections::Across(g,arm,i,32.);b && b->Left.FirstDryM && b->Right.FirstDryM)
                {
                    w.MaxWidthM=std::max(w.MaxWidthM,*b->Left.FirstDryM+*b->Right.FirstDryM);
                    ++w.WidthSamples;
                }
            }
        }
        return true;
    };
    if(!follow(a.Reach,start,stop)) return w;
    w.Connected=true;
    const auto main=g.Course(0);
    if(g.Mouth()>=int(main.size())) return w;
    int next=stop;
    if(a.Reach)
    {
        if(!follow(a.Reach,stop,int(line.size())-1)) return w;
        next=g.Junction(a.Reach);
        if(next<0 || next>g.Mouth()) return w;
        const auto& end=line.back();const auto& join=main[next];
        if(end.X!=join.X || end.Y!=join.Y || end.StageM!=join.StageM) return w;
    }
    w.ToSea=follow(0,next,g.Mouth()) && main[g.Mouth()].StageM==0.;
    return w;
}

// SI read-only proposal. The single flow owner supplies all exclusions
// for the same physical intake and interval, disjoint and already totaled.
// No change to Confluence or Ingenuity, no joules to spend.
struct Supply
{
    Reach Site{};
    U64 WaterRevision{},Interval{},Ledger{},LossModel{},MachineSpec{};
    double UpstreamM3s{},ReservedM3s{},BypassM3s{},AllocatedM3s{};
    double LossM{},Efficiency{};
    bool Disjoint{},InstallationClear{},ReturnClear{};
};
// Use only the water owner's signed simultaneous local input rates.
// SurveySpur has no such rates. Do not substitute coast or tank data.
template<class Rate>
std::optional<double> Intake(const Ground& g,const Water& w,const Rate& rate)
{
    if(!w.Connected || w.Site.Terrain!=g.Digest() || w.Site.Arm<0 || w.Site.Arm>=3 ||
       g.Bar() || w.Site.Intake<0) return {};
    const auto routed=Land::Transfer::Route(g,rate);
    if(!routed || w.Site.Intake>=int(routed->Line[w.Site.Arm].size())) return {};
    return routed->Line[w.Site.Arm][w.Site.Intake].OutM3s;
}
struct Estimate {double AvailableM3s,NetM,Watts;};
inline std::optional<Estimate> Power(const Water& w,U64 waterRevision,U64 interval,
                                     const std::optional<Supply>& value)
{
    if(!value || !w.Connected || !w.Site.Terrain || w.Site.Arm<0 || w.Site.Intake<0 ||
       w.Site.Intake>=w.Site.Return || !(w.GrossM>=0.) || !std::isfinite(w.GrossM)) return {};
    const auto& q=*value;
    if(q.Site!=w.Site || !interval || !waterRevision || q.WaterRevision!=waterRevision ||
       q.Interval!=interval || !q.Ledger || !q.LossModel || !q.MachineSpec || !q.Disjoint ||
       !q.InstallationClear || !q.ReturnClear || !(q.Efficiency>=0. && q.Efficiency<=1.)) return {};
    for(double v:{q.UpstreamM3s,q.ReservedM3s,q.BypassM3s,q.AllocatedM3s,q.LossM})
        if(!std::isfinite(v) || v<0.) return {};
    const double used=q.ReservedM3s+q.BypassM3s+q.AllocatedM3s;
    if(used>q.UpstreamM3s) return {};
    const double flow=q.UpstreamM3s-used,head=std::max(0.,w.GrossM-q.LossM);
    // Fresh water at 1000 kg/m^3, standard gravity as in PortV1.
    const double watts=9806.65*flow*head*q.Efficiency;
    if(!std::isfinite(watts)) return {};
    return Estimate{flow,head,watts};
}
}

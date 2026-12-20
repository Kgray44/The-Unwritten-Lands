#pragma once
#include "Survivor.h"

namespace Verdant::Relics::TimberPath
{
// Read-only necessary conditions on a proposed stroke. Reconstruct from
// the original event every time. Do not move the instance, replace the
// source event, debit energy, assign a load rating or transfer a grant.
struct Stroke
{
    std::uint64_t Id,Generation;
    double FromM,ToM;
    Frame Start,Finish;
    std::array<Contact,11> Landings{};
    double ResidualM=0.,MinBiteM=0.,MaxBiteM=0.;
};
struct Lane
{
    unsigned Ordinal;
    double X0,Y0,X1,Y1,RadiusM,LowM,HighM;
};

// Live matches both original registrations and unchanged host rights.
// Sweep must screen the complete moving disc against all OTHER grants
// (also hidden proposals), controls, water and edits. Do not ignore the
// whole terrain actor, all woody groups, or the surviving parent.
// Approve requires the actual live source at FromM, unoccupied shelter,
// owner authority, separate body sweep, upstream supports, current
// transaction and withdrawal of surface attachments. Recheck at commit.
// The motion study permits translation toward the butt only.
template<class Ground,class Live,class Sweep,class Approve>
std::optional<Stroke> Inspect(const World& w,const Canopy& trees,const FirstGrowth::Candidates& sites,
    const Survivor::Pair& pair,double from,double to,const Ground& ground,const Live& live,
    const Sweep& sweep,const Approve& approve)
{
    const auto& e=pair.Fallen;
    if (!(from>=0. && to>=from && std::isfinite(to)) || e.Id!=Survivor::MapleLog ||
        e.Code!=Hollow || e.Past.Stage!=Phase::Weathered || e.RootPit ||
        !Survivor::Current(w,trees,sites,pair,ground,live)) return {};
    const auto& pose=e.Bed.Pose;
    const auto& f=pose.Forward;
    const auto h=std::hypot(f.X,f.Y);
    if (!(h>0. && h<=1. && pose.Up.Z>0.) || e.Bed.Count!=8) return {};
    Stroke path{e.Id,pair.Generation,from,to,pose,pose};
    path.Start.Origin=pose.At(-from);
    path.Finish.Origin=pose.At(-to);

    // Fixed-angle translation. Extend all original all-tier bands and
    // the mouth corridor continuously back to the source. Requiring the
    // entire prefix prevents clearance by jumping an earlier obstacle.
    for (unsigned i=0;i<e.Bed.Count;++i)
    {
        auto q=e.Bed.Holds[i];
        q.Back+=to*h;
        if (!Support(w,q,Art::MaxGrade,Art::MaxResidual) || !ClearBand(q,ground)) return {};
    }
    namespace T=Terra::Woodland::Support;
    const auto full=[&](double a,double b,double half,double depth){
        const auto at=[&](double x,double y){
            const auto p=pose.At(x,y,depth);
            return T::Point{p.X,p.Y,p.Z};
        };
        return T::Sweep(w,{at(a-to,-half),at(b,-half),at(b,half),at(a-to,half)},f.X/h,f.Y/h);
    };
    const auto plane=full(0.,Art::SupportX,Art::SupportHalfWidth,0.);
    const auto keel=full(Art::KeelFirst,Art::KeelLast,Art::KeelHalfWidth,-Art::KeelDepth);
    if (!plane || !keel || !(plane->Residual()<=Art::MaxResidual &&
        keel->Min*pose.Up.Z>=.012 && keel->Max*pose.Up.Z<=.048)) return {};
    path.ResidualM=plane->Residual();
    path.MinBiteM=keel->Min*pose.Up.Z;
    path.MaxBiteM=keel->Max*pose.Up.Z;
    for (unsigned i=0;i<path.Landings.size();++i)
    {
        const auto q=path.Finish.At(Art::KeelFirst+.5*i,0.,-Art::KeelDepth);
        const auto site=w.At(q.X,q.Y);
        if (!site || !Woods::Usable(*site)) return {};
        const auto gap=q.Z-site->ElevationM;
        if (!(gap>=-.050 && gap<=-.011)) return {};
        path.Landings[i]={{q.X,q.Y,site->ElevationM},Art::KeelHalfWidth,gap};
    }
    // Use the original enclosing discs, preserving all cap radii.
    // The low and high extrema include both translated endpoints.
    unsigned count=0;
    for (const auto& p:sites.Parts)
    {
        if (p.Event!=e.Id) continue;
        if (p.Form!=Hollow || p.Count!=61 || p.Ordinal!=count++) return {};
        const Lane lane{p.Ordinal,p.X,p.Y,p.X-to*f.X,p.Y-to*f.Y,p.RadiusM,
            p.LowM-std::max(0.,to*f.Z),p.HighM-std::min(0.,to*f.Z)};
        if (sweep(pair,lane)!=true) return {};
    }
    if (count!=61 || approve(pair,path)!=true || !Survivor::Current(w,trees,sites,pair,ground,live)) return {};
    return path;
}
}

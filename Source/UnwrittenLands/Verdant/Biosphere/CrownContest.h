#pragma once
#include "Belt.h"
#include "../Arbor/Bankwood.h"
#include "../Arbor/BranchSupport.h"
#include "../Arbor/YoungBands.h"
#include <string_view>

// Only for a new population before the first adult. A different control
// must receive a different world identity, even on identical terrain.
namespace Verdant::Biosphere::Woodland::CrownContest
{
enum class Rule : std::uint64_t
{
    Catalogue=0x5633433700000001ull, Display=0x5633433700000002ull,
    Layered=0x5633433700000003ull, Tips=0x5633433700000004ull,
    Oriented=0x5633433700000005ull, Distal=0x5633433700000006ull
};
inline constexpr double Pad=.024,ReadbackM=.002;
static_assert(Pad>ReadbackM && Pad>=Lineage::GuardM);
using Band=Arbor::CrownBands::Band;
struct Span
{
    const Arbor::CrownBands::Profile* Model;
    std::span<const Band> Hard;
    double Root,Radius,Peak; // scaled, before pose guard
    bool Body;
    std::string_view Mesh;
    const Arbor::BranchSupport::Profile* Planes;
};

inline std::optional<Span> Measure(const Belt::Row& row)
{
    const auto& p=row.Tree;
    const auto* art=TreeArt::Find(p.Form);
    if (!p.Id || !art || art->Intent==TreeArt::Collision::RequiresAuthority ||
        !(p.Scale>=art->MinScale && p.Scale<=art->MaxScale && p.Yaw>=0. && p.Yaw<=360. &&
          row.Growth.Exposure>=0. && row.Growth.Exposure<=1. &&
          row.Growth.Maturity>=0. && row.Growth.Maturity<=1. && std::isfinite(p.X+p.Y+p.Z))) return {};
    const bool body=art->Intent==TreeArt::Collision::ExistingProxy;
    if (row.Slope && (!body || (p.Form!=101 && !Arbor::Hillside::BankFor(p.Form)))) return {};
    const auto* model=body ? Arbor::CrownBands::Find(p.Form,p.Id,row.Growth.Exposure,row.Growth.Maturity,row.Slope)
                           : Arbor::YoungBands::Find(p.Form);
    if (!model || model->Code!=p.Form || model->RootM!=art->RootM || !model->Mesh ||
        model->Bands.empty() || model->Bands.size()>32) return {};
    const auto* branches=Arbor::BranchBands::Find(p.Form,model->Slot,row.Slope);
    // Only the certified models distinguish distal tips. No guessed
    // inner percentage, uncovered slab or slot fallback.
    const bool expected=p.Form==101 || p.Form==202 || p.Form==302;
    if (bool(branches)!=expected || (branches && (!branches->Mesh ||
        std::string_view(branches->Mesh)!=model->Mesh ||
        branches->Full.data()!=model->Bands.data() ||
        branches->Full.size()!=model->Bands.size()))) return {};
    const auto hard=branches ? branches->Hard : model->Bands;
    if (hard.size()!=model->Bands.size()) return {};
    double peak=0.,last=-100.;
    for (std::size_t k=0;k<hard.size();++k)
    {
        const auto& a=model->Bands[k];
        const auto& b=hard[k];
        if (!(a.LowM>=last && a.LowM<a.HighM && a.LowM==b.LowM && a.HighM==b.HighM &&
              a.HighM<=20. && b.RadiusM>=0. && b.RadiusM<=a.RadiusM &&
              a.RadiusM>0. && a.RadiusM<=art->CrownM)) return {};
        peak=std::max(peak,a.RadiusM);
        last=a.HighM;
    }
    const std::string_view mesh=row.Slope && p.Form==203 ? "SM_Scaffold_Reach" : model->Mesh;
    const auto* planes=Arbor::BranchSupport::Find(mesh);
    if (body && p.Form!=103 && !planes) return {};
    if (planes && (planes->Full.data()!=model->Bands.data() || planes->Hard.data()!=hard.data() ||
        planes->Rows.size()!=hard.size() || planes->Full.size()!=hard.size() ||
        planes->Hard.size()!=hard.size())) return {};
    const double root=body ? std::max(art->RootM,1.15) : art->RootM;
    return Span{model,hard,root*p.Scale,art->CrownM*p.Scale,peak*p.Scale,body,mesh,planes};
}

enum class Meeting { Apart, Proxy, Root, Spacing, Protected, Slot, Vertical, Directional, Foliage };

inline bool Allows(Rule r,Meeting m)
{
    switch (r)
    {
        case Rule::Catalogue:return m==Meeting::Apart;
        case Rule::Display:return m==Meeting::Apart || m==Meeting::Slot;
        case Rule::Layered:return m==Meeting::Apart || m==Meeting::Slot || m==Meeting::Vertical;
        case Rule::Tips:return m==Meeting::Apart || m==Meeting::Slot || m==Meeting::Vertical || m==Meeting::Foliage;
        case Rule::Oriented:return m==Meeting::Directional || Allows(Rule::Layered,m);
        case Rule::Distal:return m==Meeting::Directional || Allows(Rule::Tips,m);
        default:return false;
    }
}

inline constexpr double Pi=3.14159265358979323846;
inline constexpr double Degrees=Pi/180.;
inline constexpr double Step=Pi/8.;
static_assert(Arbor::BranchSupport::Revision==10301);

struct Axis
{
    double Angle,Gap;
};
inline std::array<Axis,5> Normals(const Stem& a,const Stem& b,double d)
{
    const double axis=std::atan2(b.Y-a.Y,b.X-a.X);
    const auto first=[](double yaw,double angle)
    {
        const double local=yaw*Degrees;
        return local+std::floor((angle-local)/Step)*Step;
    };
    const double left=first(a.Yaw,axis),right=first(b.Yaw,axis+Pi)-Pi;
    std::array<Axis,5> out{};
    unsigned i=0;
    for (double angle:{axis,left,left+Step,right,right+Step})
        out[i++]={angle,d*std::cos(angle-axis)-2.*Pad};
    return out;
}
inline double Extent(const Span& x,const Stem& t,std::size_t k,bool hard,double angle)
{
    const double r=(hard ? x.Hard : x.Model->Bands)[k].RadiusM;
    if (!x.Planes) return t.Scale*r;
    const auto h=Arbor::BranchSupport::Support(*x.Planes,k,hard,angle-t.Yaw*Degrees);
    return t.Scale*(h && *h>=0. && *h<=r ? *h : r);
}
// The limits are projections on normals, not radial wedges. Distance
// must be projected too. Hard/Full and Full/Hard may separate on two
// different normals but MUST each separate on every common slab.
inline Meeting Project(const std::array<Axis,5>& normals,const Stem& a,const Span& x,
                       std::size_t i,const Stem& b,const Span& y,std::size_t j)
{
    bool left=false,right=false;
    for (const Axis axis:normals)
    {
        const double p=Extent(x,a,i,false,axis.Angle),q=Extent(y,b,j,false,axis.Angle+Pi);
        if (axis.Gap>p+q) return Meeting::Directional;
        left=left || axis.Gap>Extent(x,a,i,true,axis.Angle)+q;
        right=right || axis.Gap>p+Extent(y,b,j,true,axis.Angle+Pi);
    }
    return left && right ? Meeting::Foliage : Meeting::Protected;
}

// Call only with the result of Measure on these exact two rows. All
// equations use closed sweeps on both sides, including slab boundaries.
// Parent wind is already in the bands. Position error is additional.
inline Meeting Compare(const Stem& a,const Span& x,const Stem& b,const Span& y,bool project)
{
    const double d=std::hypot(a.X-b.X,a.Y-b.Y);
    const bool solid=x.Body && y.Body;
    if (solid && d<=1.80+.205*(a.Scale+b.Scale)+2.*Pad) return Meeting::Proxy;
    if (d<=x.Root+y.Root+.14+2.*Pad) return Meeting::Root;
    if (d<=std::max(solid ? 2.46 : 1.63,(solid ? .46 : .36)*(x.Radius+y.Radius))+2.*Pad)
        return Meeting::Spacing;
    if (d>x.Radius+y.Radius+2.*Pad) return Meeting::Apart;
    if (d>x.Peak+y.Peak+2.*Pad) return Meeting::Slot;
    const double gap=d-2.*Pad;
    bool tips=false,oriented=false;
    const auto axes=project ? Normals(a,b,d) : std::array<Axis,5>{};
    std::size_t start=0;
    for (std::size_t i=0;i<x.Hard.size();++i)
    {
        const auto& p=x.Model->Bands[i];
        const double lo=a.Z+p.LowM*a.Scale,hi=a.Z+p.HighM*a.Scale;
        while (start<y.Hard.size() && b.Z+y.Model->Bands[start].HighM*b.Scale+2.*Pad<lo) ++start;
        for (std::size_t j=start;j<y.Hard.size();++j)
        {
            const auto& q=y.Model->Bands[j];
            if (hi+2.*Pad<b.Z+q.LowM*b.Scale) break;
            if (gap>p.RadiusM*a.Scale+q.RadiusM*b.Scale) continue;
            if (project)
            {
                const auto m=Project(axes,a,x,i,b,y,j);
                if (m==Meeting::Protected) return m;
                if (m==Meeting::Foliage) tips=true;
                oriented=true;
                continue;
            }
            if (gap<=x.Hard[i].RadiusM*a.Scale+q.RadiusM*b.Scale ||
                gap<=p.RadiusM*a.Scale+y.Hard[j].RadiusM*b.Scale) return Meeting::Protected;
            tips=true;
        }
    }
    return tips ? Meeting::Foliage : oriented ? Meeting::Directional : Meeting::Vertical;
}
}

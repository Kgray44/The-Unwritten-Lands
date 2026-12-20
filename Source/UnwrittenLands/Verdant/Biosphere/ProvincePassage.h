#pragma once
#include "ProvinceDry.h"
#include "ForestAccess.h"
#include "ForestPacking.h"

// Read-only diagnosis of a short, preselected walk on a registered
// province. A conservative horizontal sweep, never a movement grant.
// The caller supplies the actual capsule, movement limit and all other
// physical vetoes. No camera or sightline influences placement.
namespace Verdant::Biosphere::ForestTiles::Passage
{
namespace W=Waterside;
namespace R=Registered;
struct Line
{
    double AX,AY,BX,BY,RadiusM,HeightM,GradeLimit;
    double Length() const {return std::hypot(BX-AX,BY-AY);}
    bool Valid() const
    {
        const double extent=std::max({std::abs(AX),std::abs(AY),std::abs(BX),std::abs(BY)});
        return std::isfinite(AX+AY+BX+BY+HeightM+GradeLimit) && Length()>=.000001 && Length()<=16. &&
            RadiusM>0. && RadiusM<=1. && HeightM>=2.*RadiusM && GradeLimit>0. &&
            extent+std::hypot(RadiusM+GuardM,.125)<1024.;
    }
};
struct Report
{
    W::Window Stamp;
    Line Route;
    W::U::Limit Terrain;
    unsigned Bodies{};
    std::uint64_t LimitingId{};
    std::optional<double> TrunkGapM; // minimum among the inspected neighbours only
    bool Fixed{};
    bool Clear(const W::Window& current) const
    {
        return current==Stamp && Route.Valid() && Fixed && Terrain.MaxGrade<=Route.GradeLimit &&
            Terrain.Dry(current.Envelope,current.FreeboardM+W::ReadbackM+1.e-9) &&
            ((!Bodies && !LimitingId && !TrunkGapM) ||
             (Bodies && LimitingId && TrunkGapM && *TrunkGapM>1.e-9));
    }
};

namespace Detail
{
// Project the measured capsule centre onto the path, including its two
// endpoints. Charge the whole projected tilt on top of the true radius.
// This may reject a pass at a different altitude. It never credits one.
inline double Margin(const Line& q,const R::Capsule& c)
{
    const double dx=q.BX-q.AX,dy=q.BY-q.AY;
    const double x=c.Centre.X-q.AX,y=c.Centre.Y-q.AY;
    const double u=std::clamp((x*dx+y*dy)/(dx*dx+dy*dy),0.,1.);
    const double tilt=(.5*c.HeightM-c.RadiusM)*std::hypot(c.Axis.X,c.Axis.Y);
    return std::hypot(x-u*dx,y-u*dy)-(q.RadiusM+GuardM+c.RadiusM+tilt);
}
}

// Adults reads every complete crossed owner including hidden cells.
// Measured(window,row) returns the actual registered instance and body.
// Other(window,line,guard) checks the full upright movement volume,
// including every non-tree obstacle, role mask, step and headroom.
// The active generation binds all four readers and the final surface.
template<class Water,class Source,class Adults,class Measured,class Other>
std::optional<Report> Inspect(const Water& stage,const Source& src,const Line& q,
    const Adults& adults,const Measured& measured,const Other& other)
{
    const auto& w=stage.Bound;
    const auto& k=w.Forest;
    const auto current=[&](W::U::Key key)
    {
        return key==w.Envelope && stage.Current(k) && src.Current(k);
    };
    if (!q.Valid() || &src.Land!=&stage.Ground || &src.Claims.Stage!=&stage || !current(w.Envelope)) return {};
    const std::optional<bool> fixed=other(w,q,GuardM);
    if (!fixed) return {};
    const auto bed=W::U::Sweep(stage.Ground,w.Envelope,q.AX,q.AY,q.BX,q.BY,
                              q.RadiusM+GuardM,stage.Face,current);
    if (!bed || !bed->Faces || !std::isfinite(bed->GapM+bed->MaxGrade)) return {};
    Report out{w,q,*bed,0,0,{},*fixed};
    // Signed 101/102/103/202/203/302: max centre offset sqrt(.04²+.02²)
    // plus .16 radius, scale <= 1.06. The complete registered error is
    // bounded by BodyFits. Widen the search by a further 1 mm for ties.
    const double reach=.5*q.Length()+q.RadiusM+GuardM+.205*1.06+W::ReadbackM+.001;
    bool valid=true;
    if (!Nearby(k,.5*(q.AX+q.BX),.5*(q.AY+q.BY),reach,adults,[&](const Row& p)
    {
        if (!p.Solid || !valid) return;
        const std::optional<R::Measurement> m=measured(w,p);
        if (!m || !m->Body || !p.Tree.Id || !(p.Tree.Scale>0. && p.Tree.Scale<=1.06) ||
            !R::Validate(k,src,p,*m)) {valid=false;return;}
        const auto& body=*m->Body;
        if (!(body.RadiusM>0. && body.HeightM>=2.*body.RadiusM &&
            std::abs(R::Distance(body.Axis,{})-1.)<=1.e-6)) {valid=false;return;}
        const double gap=Detail::Margin(q,body);
        if (!std::isfinite(gap)) {valid=false;return;}
        ++out.Bodies;
        if (!out.TrunkGapM || gap<*out.TrunkGapM || (gap==*out.TrunkGapM && p.Tree.Id<out.LimitingId))
        {
            out.TrunkGapM=gap;
            out.LimitingId=p.Tree.Id;
        }
    }) || !valid || !current(w.Envelope)) return {};
    return out;
}
}

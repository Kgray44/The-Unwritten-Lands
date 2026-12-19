#pragma once
#include "Crags.h"
#include "UplandsStudy.h"

namespace Terra::Valley::Crags
{
// One fresh study only. The old Drumlins control still owns Wildwood.
inline constexpr Coast::U32 Signature=0x3f4774a5u;
inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    return version==Recipe && f.Seed==204 && f.Radius==Half && f.Relief==84. &&
        producer==Producer && digest==Signature;
}

// Feed the actual aligned, obstacle-aware course in Creek.cpp before its
// tidal tail. Never accept the control's terrain identity or an empty fit.
namespace Check
{
static_assert(Uplands::Woodland.Terrain.Digest==0x845b1ddbu && Uplands::Woodland.Obstacles==2);
inline std::optional<Uplands::Survey> Aligned(Coast::U32 signature,const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q,
                                            const Uplands::Study& control=Uplands::Woodland)
{
    if (control.Terrain.Seed!=f.Seed || control.Obstacles<0 || size_t(control.Obstacles)>control.Reference.size())
        return {};
    if (!w.Valid() || version!=Recipe || w.Digest!=signature || w.Field.Seed!=f.Seed ||
        w.Field.Radius!=f.Radius || w.Field.Relief!=f.Relief) return {};
    auto t=control.Terrain;
    t.Digest=signature;
    Uplands::Survey out;
    auto& p=out.Route;
    if (!Arrival::Checks::Drainage(w,t) || !Arrival::Checks::Strip(w,p) ||
        r.Count!=t.FittedPoints || r.Cell!=Step || r.Divisions!=16 || r.Pitch!=.25 ||
        !r.SmoothBed || !r.Shelves || r.Rocks.size()!=size_t(control.Obstacles) ||
        q.AreaM2!=t.AreaM2 || q.End!=t.Sections/q.Subdivisions || q.End>=r.Count || q.Supply.size()!=size_t(t.Sections) ||
        q.VelocityUnit!=1.8 || q.Spring!=q.Supply.front() || q.Rate!=q.Supply.back() ||
        !(q.Rate>q.Spring && q.Spring>0. && std::abs(q.Rate-t.OutletM3s)<.0001)) return {};
    for (int i=0;i<control.Obstacles;++i)
    {
        const auto& a=r.Rocks[i];
        const auto& b=control.Reference[i];
        if (!(std::hypot(a.X-b.X,a.Y-b.Y,a.Top-b.Top)<.0001 &&
            std::hypot(a.U-b.U,a.V-b.V)<.00001 && std::hypot(a.A-b.A,a.B-b.B)<.0001)) return {};
    }
    const int first=w.Course.Points[0].Index;
    const int bank=w.Course.Points[t.CoursePoints-2].Index;
    const auto& end=w.Course.Points[t.CoursePoints-1];
    const auto& tip=r.Path[r.Count-1];
    if (r.Path[0].X!=X(first) || r.Path[0].Y!=Y(first) ||
        !(std::abs(tip.X-Coast::Mix(X(bank),X(end.Index),end.Fraction))<1.e-7 &&
          std::abs(tip.Y-Coast::Mix(Y(bank),Y(end.Index),end.Fraction))<1.e-7 &&
          std::abs(tip.Z)<1.e-7)) return {};
    const double pad=Coast::Rill::MaxWidth+.09+3.+1.36+r.Pitch+Step;
    p.BankClearanceM=Half;
    for (int i=0;i<r.Count;++i)
    {
        const auto& b=r.Path[i];
        if (!(std::abs(b.X)<480. && std::abs(b.Y)<480. && std::isfinite(b.Z+b.Along) &&
            r.Width[i]>0. && r.Width[i]<=Coast::Rill::MaxWidth && r.Apron[i]>=0. &&
            std::isfinite(r.Apron[i]+r.Turn[i]+r.Stone[i]+r.FlowFocus[i]+r.HalfTurnTangent[i]))) return {};
        p.BankClearanceM=std::min(p.BankClearanceM,Arrival::South-b.Y-pad);
        if (!i) continue;
        const auto& a=r.Path[i-1];
        if (!(b.Z<=a.Z && b.Along>a.Along+.01 &&
            std::abs(std::hypot(b.X-a.X,b.Y-a.Y)-(b.Along-a.Along))<1.e-7)) return {};
    }
    if (!(p.BankClearanceM>0. && std::hypot(std::max(0.,tip.X-Arrival::East-pad),
        std::max(0.,Arrival::South-tip.Y-pad))>24.*1.25)) return {};
    const auto ground=[&](double x,double y){
        const auto a=Coast::RillFace(x/Step,y/Step);
        const int k=Index(a.X+128,a.Y+128);
        return .01*a.At(w.HeightCm(k),w.HeightCm(k+a.Step),w.HeightCm(k+a.Step*Width));};
    for (int k=0;k<t.Sections;++k)
    {
        const auto s=Coast::Discharge::Sample(f,r,ground,k/q.Subdivisions,double(k%q.Subdivisions)/q.Subdivisions);
        const auto err=std::abs(s.Flow(q.Gains[k])*q.VelocityUnit-q.Supply[k]);
        if (!(err<.0001 && q.Gains[k]>0. && std::isfinite(q.Gains[k])) ||
            (k && q.Supply[k]<q.Supply[k-1])) return {};
        out.MaxFluxErrorM3s=std::max(out.MaxFluxErrorM3s,err);
    }
    p.SpringM3s=q.Spring;
    p.OutletM3s=q.Rate;
    return out;
}
}

inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!Matches(f,version,w.Producer,w.Digest)) return {};
    return Check::Aligned(Signature,f,version,w,r,q);
}
}

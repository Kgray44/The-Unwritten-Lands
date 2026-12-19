#pragma once
#include "Drumlins.h"
#include "CoveArrival.h"

namespace Terra::Valley::Uplands
{
// Regression controls for new-world studies. Generate works independently
// of these examples. No entry here grants a world ID, travel or a save.
struct Study
{
    Arrival::Trial Terrain;
    int Obstacles;
    // Measured SM_BoulderFit contacts from the existing placement pass.
    // Only compare these references. Never spawn from this table.
    std::array<Coast::ChannelRock,3> Reference;
};
inline constexpr Study Studies[]={
    {{205,0x1d843395u,58,162,755,81568,.387033095},1,{{
        {91.289514,-50.508167,.702038,.712140,.375454,.290439,5.036282}
    }}},
    {{207,0xbf9257bau,45,127,565,106976,.106700193},3,{{
        {-68.554422,-50.762171,-.499321,.866417,1.437917,1.193487,11.538310},
        {-78.553909,-48.830574,.827235,-.561856,1.839193,1.499931,13.097020},
        {-57.412946,-51.232102,-.779589,-.626292,.956958,.718400,10.975099}
    }}},
    {{222,0x88e632a1u,57,155,725,70928,.476467356},0,{}}
};
inline constexpr Study Woodland={
    {204,0x845b1ddbu,52,144,675,38864,.505548214},2,{{
        {-70.123627961,-47.186514549,-.988283190,-.152631374,.668811578,.446000613,18.995652745},
        {14.755077732,-46.259313215,-.818720525,-.574192217,.335593679,.251363657,10.371284799}
    }}
};

inline constexpr const Study* Find(const Coast::Field& f,int version)
{
    if (version!=Recipe || f.Radius!=Half || f.Relief!=84.) return nullptr;
    for (const auto& s:Studies) if (s.Terrain.Seed==f.Seed) return &s;
    return nullptr;
}

inline constexpr bool Matches(const Coast::Field& f,int version,Coast::U32 producer,Coast::U32 digest)
{
    if (producer==Drumlins::Producer)
        return version==Recipe && f.Radius==Half && f.Relief==84. &&
            f.Seed==Woodland.Terrain.Seed && digest==Woodland.Terrain.Digest;
    const auto* s=Find(f,version);
    return s && producer==Producer && s->Terrain.Digest==digest;
}

struct Survey
{
    Arrival::Passage Route{};
    double MaxFluxErrorM3s=0.;
    bool operator==(const Survey&) const=default;
};

// Offline check of the existing fitted course before tidal extension.
// Use the supported stock obstacles from Creek.cpp in original order.
// Never run from the frame loop. No solver, placement or water writes.
inline std::optional<Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                    const Coast::Rill& r,const Coast::Discharge& q)
{
    const auto* s=w.Producer==Drumlins::Producer ? &Woodland : Find(f,version);
    if (!s || !Matches(f,version,w.Producer,w.Digest) || !w.Valid() ||
        w.Field.Seed!=f.Seed || w.Field.Radius!=f.Radius || w.Field.Relief!=f.Relief) return {};
    Survey out;
    auto& p=out.Route;
    const auto& t=s->Terrain;
    if (!Arrival::Checks::Drainage(w,t) || !Arrival::Checks::Strip(w,p) ||
        r.Count!=t.FittedPoints || r.Cell!=Step || r.Pitch!=.25 || r.Divisions!=16 || !r.SmoothBed || !r.Shelves ||
        r.Rocks.size()!=size_t(s->Obstacles) || q.AreaM2!=t.AreaM2 ||
        q.End!=t.Sections/Coast::Discharge::Subdivisions || q.End>=r.Count ||
        q.Supply.size()!=size_t(t.Sections) || q.VelocityUnit!=1.8 ||
        !(q.Rate>q.Spring && q.Spring>0. && std::abs(q.Rate-t.OutletM3s)<.0001) ||
        q.Spring!=q.Supply.front() || q.Rate!=q.Supply.back()) return {};
    for (size_t i=0;i<r.Rocks.size();++i)
    {
        const auto& a=r.Rocks[i];
        const auto& b=s->Reference[i];
        if (!(std::hypot(a.X-b.X,a.Y-b.Y,a.Top-b.Top)<.0001 &&
            std::hypot(a.U-b.U,a.V-b.V)<.00001 && std::hypot(a.A-b.A,a.B-b.B)<.0001)) return {};
    }

    const auto& start=w.Course.Points[0];
    const auto& bank=w.Course.Points[t.CoursePoints-2];
    const auto& tide=w.Course.Points[t.CoursePoints-1];
    const auto& mouth=r.Path[r.Count-1];
    const auto xy=[&](auto coord){return Coast::Mix(coord(bank.Index),coord(tide.Index),tide.Fraction);};
    if (r.Path[0].X!=X(start.Index) || r.Path[0].Y!=Y(start.Index) ||
        !(std::abs(mouth.Z)<1.e-7 && std::abs(mouth.X-xy(X))<1.e-7 &&
          std::abs(mouth.Y-xy(Y))<1.e-7)) return {};

    // All study courses pass south of the walk. Bound every segment by
    // the full bank carve, a coarse stitch cell and the entire tidal tail.
    using Coast::Rill;
    const double pad=Rill::MaxWidth+.09+3.+1.36+r.Pitch+Step;
    p.BankClearanceM=Half;
    for (int k=0;k<r.Count;++k)
    {
        const auto& a=r.Path[k];
        if (!(std::abs(a.X)<480. && std::abs(a.Y)<480. && std::isfinite(a.Z+a.Along) &&
            r.Width[k]>0. && r.Width[k]<=Rill::MaxWidth && std::isfinite(r.Apron[k]) &&
            r.Apron[k]>=0. && std::isfinite(r.Stone[k]+r.Turn[k]+r.HalfTurnTangent[k]+r.FlowFocus[k]))) return {};
        p.BankClearanceM=std::min(p.BankClearanceM,Arrival::South-a.Y-pad);
        if (!k) continue;
        const auto& prev=r.Path[k-1];
        if (!(a.Z<=prev.Z && a.Along>prev.Along+.01 &&
            std::abs(std::hypot(a.X-prev.X,a.Y-prev.Y)-(a.Along-prev.Along))<1.e-7)) return {};
    }
    const double gap=std::hypot(std::max(0.,mouth.X-Arrival::East-pad),
                                std::max(0.,Arrival::South-mouth.Y-pad));
    if (!(p.BankClearanceM>0. && gap>24.*1.25)) return {};

    const auto ground=[&](double x,double y){
        const auto hit=Coast::RillFace(x/Step,y/Step);
        const int k=Index(128+hit.X,128+hit.Y);
        return .01*hit.At(w.HeightCm(k),w.HeightCm(k+hit.Step),w.HeightCm(k+Width*hit.Step));};
    for (int k=0;k<t.Sections;++k)
    {
        if (!(q.Gains[k]>0. && std::isfinite(q.Gains[k])) || (k && q.Supply[k]<q.Supply[k-1])) return {};
        const auto section=Coast::Discharge::Sample(f,r,ground,k/q.Subdivisions,double(k%q.Subdivisions)/q.Subdivisions);
        const double error=std::abs(section.Flow(q.Gains[k])*q.VelocityUnit-q.Supply[k]);
        if (!(error<.0001)) return {};
        out.MaxFluxErrorM3s=std::max(out.MaxFluxErrorM3s,error);
    }
    p.SpringM3s=q.Spring;
    p.OutletM3s=q.Rate;
    return out;
}
}

#pragma once
#include "Ravines.h"
#include "UplandsStudy.h"

namespace Terra::Valley::Ravines
{
// Only this fresh editor comparison. The single supported stone, source,
// outlet and contributing area match the original study. Compare with
// Creek's own obstacle and signed supply before appending the tidal tail.
inline std::optional<Uplands::Survey> Inspect(const Coast::Field& f,int version,const World& w,
                                            const Coast::Rill& r,const Coast::Discharge& q)
{
    if (!w.Valid() || !Matches(f,version,w.Producer,w.Digest) || !Accepts(w.Field,version)) return {};
    constexpr auto control=Uplands::Find(Coast::Field{205,512.,84.},Recipe);
    static_assert(control->Terrain.Digest==0x1d843395u && control->Obstacles==1);
    auto trial=control->Terrain;
    trial.Digest=Signature;
    Uplands::Survey out;
    if (r.Divisions!=16 || !Arrival::Checks::Drainage(w,trial) || !Arrival::Checks::Strip(w,out.Route) ||
        !Arrival::Checks::Fitted(w,trial,r,q,out.Route)) return {};
    const auto& a=r.Rocks.front();
    const auto& b=control->Reference[0];
    if (!(std::hypot(a.X-b.X,a.Y-b.Y,a.Top-b.Top)<.0001 &&
        std::hypot(a.U-b.U,a.V-b.V)<.00001 && std::hypot(a.A-b.A,a.B-b.B)<.0001)) return {};
    // Keep the control's full-width south bound as well as Fitted's
    // per-segment and tidal clearance test. Report the tighter margin.
    const double pad=Coast::Rill::MaxWidth+.09+3.+1.36+r.Pitch+Step;
    for (int i=0;i<r.Count;++i)
    {
        if (!std::isfinite(r.Stone[i]+r.Turn[i]+r.HalfTurnTangent[i]+r.FlowFocus[i])) return {};
        out.Route.BankClearanceM=std::min(out.Route.BankClearanceM,Arrival::South-r.Path[i].Y-pad);
    }
    if (!(out.Route.BankClearanceM>0.)) return {};
    const auto ground=[&](double x,double y){
        const auto hit=Coast::RillFace(x/Step,y/Step);
        const int k=Index(128+hit.X,128+hit.Y);
        return .01*hit.At(w.HeightCm(k),w.HeightCm(k+hit.Step),w.HeightCm(k+Width*hit.Step));};
    for (int k=0;k<trial.Sections;++k)
    {
        const auto section=Coast::Discharge::Sample(f,r,ground,k/q.Subdivisions,double(k%q.Subdivisions)/q.Subdivisions);
        const double error=std::abs(section.Flow(q.Gains[k])*q.VelocityUnit-q.Supply[k]);
        if (!(error<.0001)) return {};
        out.MaxFluxErrorM3s=std::max(out.MaxFluxErrorM3s,error);
    }
    return out;
}
}

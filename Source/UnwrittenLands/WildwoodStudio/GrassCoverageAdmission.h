#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace WildwoodStudio::Ecology::GrassCoverage
{
// Geometry planning only. A top-down triangle union is not a rendered optical
// coverage, color or transmittance measurement. Never infer blades from bounds.
enum class Layer { Near, Far };
enum class Decision { InactiveHabitat, NoMeasuredSource, ImpossibleUnderBudget, PotentialRequiresActualPlacementAndRender };
struct Source
{
    unsigned Id=0;
    double WidthM=0.,DepthM=0.,HeightM=0.,TopUnionM2=0.,Scale=1.;
    std::uint64_t Triangles=0;
    bool NativeBoundsVerified=false,SourceProjectionVerified=false,FarGeometryVerified=false;
    bool Valid(Layer LayerKind)const
    {
        const bool Finite=std::isfinite(WidthM)&&std::isfinite(DepthM)&&std::isfinite(HeightM)&&std::isfinite(TopUnionM2)&&std::isfinite(Scale);
        return NativeBoundsVerified&&SourceProjectionVerified&&(LayerKind==Layer::Near||FarGeometryVerified)&&Finite&&
            WidthM>0.&&DepthM>0.&&HeightM>0.&&TopUnionM2>0.&&TopUnionM2<=WidthM*DepthM&&Triangles>0&&
            Scale>=.75&&Scale<=1.65&&HeightM*Scale>=.09&&HeightM*Scale<=.55;
    }
    double Union()const{return TopUnionM2*Scale*Scale;}
};
struct Habitat
{
    bool Valid=false,Wet=false,Channel=false;
    double WaterDepthM=0.,Slope=0.,RootPlaneNormalZ=0.,Moisture=0.,Rock=0.,DrainageDistanceM=0.,Light=0.,Patch=0.;
};
inline double Smooth(double Begin,double End,double V)
{
    const double T=std::clamp((V-Begin)/(End-Begin),0.,1.);return T*T*(3.-2.*T);
}
// Smooth response is engineering tuning, not calibrated measured PAR/lux or a
// universal botany law. Same patch coordinates/terrain field feed near and far.
// Existing physical clearance, fern exclusion and mesh seating remain separate.
inline double TargetFraction(const Habitat& H)
{
    if(!H.Valid||H.Wet||H.Channel||!std::isfinite(H.WaterDepthM+H.Slope+H.RootPlaneNormalZ+H.Moisture+H.Rock+H.DrainageDistanceM+H.Light+H.Patch)||
       H.WaterDepthM>.001||H.Slope>=.40||H.RootPlaneNormalZ<.92||H.Moisture<=.22||H.Rock>=.56||H.DrainageDistanceM<1.4||H.Light<=.55||H.Patch<=.30)return 0.;
    const double Light=Smooth(.55,.88,H.Light),Soil=Smooth(.22,.56,H.Moisture),Slope=1.-Smooth(.26,.40,H.Slope);
    const double Rock=1.-Smooth(.34,.56,H.Rock),Patch=Smooth(.30,.72,H.Patch);
    return .60*Light*Soil*Slope*Rock*Patch;
}
struct Patch
{
    std::int32_t X=0,Y=0; // signed world field cell, same near/far identity
    double EligibleAreaM2=0.;
    Habitat Conditions{};
};
struct Budget
{
    unsigned Instances=0;
    std::uint64_t SubmittedTriangles=0; // source geometry cap, NOT measured GPU work
};
struct Feasibility
{
    Decision State=Decision::InactiveHabitat;
    double TargetFraction=0.,TargetUnionM2=0.,BestUnionPerInstance=0.,BestUnionPerTriangle=0.,IdealUpperBoundM2=0.;
    unsigned Sources=0;
    unsigned IdealMinimumInstances=0;
    std::uint64_t IdealMinimumTriangles=0;
    bool ActualCoverageMeasured=false;
    bool AdmittedForProduction=false; // always false: source/projection planner only
};
inline Feasibility Assess(const Patch& P,Layer LayerKind,Budget Limits,const std::vector<Source>& Sources)
{
    Feasibility F;F.TargetFraction=TargetFraction(P.Conditions);
    if(!std::isfinite(P.EligibleAreaM2)||P.EligibleAreaM2<=0.||F.TargetFraction<=0.)return F;
    F.TargetUnionM2=P.EligibleAreaM2*F.TargetFraction;
    for(const auto& S:Sources)if(S.Valid(LayerKind))
    {
        ++F.Sources;F.BestUnionPerInstance=std::max(F.BestUnionPerInstance,S.Union());
        F.BestUnionPerTriangle=std::max(F.BestUnionPerTriangle,S.Union()/double(S.Triangles));
    }
    if(!F.Sources){F.State=Decision::NoMeasuredSource;return F;}
    // These optimistic independent maxima intentionally ignore overlap,
    // root exclusion, shadowing and exact candidate availability. If even
    // this upper bound misses the target, adding more existing plants up to
    // the reviewed budget cannot solve it. If it meets the target, that is
    // only permission to plan and render a distinct real candidate later.
    F.IdealUpperBoundM2=std::min({P.EligibleAreaM2,double(Limits.Instances)*F.BestUnionPerInstance,double(Limits.SubmittedTriangles)*F.BestUnionPerTriangle});
    const double MinInstances=std::ceil(F.TargetUnionM2/F.BestUnionPerInstance);
    const double MinTriangles=std::ceil(F.TargetUnionM2/F.BestUnionPerTriangle);
    F.IdealMinimumInstances=MinInstances>=double(std::numeric_limits<unsigned>::max())?std::numeric_limits<unsigned>::max():unsigned(MinInstances);
    F.IdealMinimumTriangles=MinTriangles>=double(std::numeric_limits<std::uint64_t>::max())?std::numeric_limits<std::uint64_t>::max():std::uint64_t(MinTriangles);
    F.State=F.IdealUpperBoundM2+1.e-9<F.TargetUnionM2?Decision::ImpossibleUnderBudget:Decision::PotentialRequiresActualPlacementAndRender;
    return F;
}
}

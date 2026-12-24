#pragma once
#include "Aero.h"
#include <limits>
namespace Kestrel
{
enum class PartRole:std::uint8_t {LeftSpar,RightSpar,Cloth,Hinge,Brace,Harness};
struct Part
{
    std::uint64_t Id=0;PartRole Role=PartRole::LeftSpar;
    double Kg=0,SpanM=0,AreaM2=0,RatedN=0,RatedMomentNm=0;
    Vec CenterM{},InertiaKgM2{};
};
struct Assembly
{
    std::uint64_t World=0,Id=0,Revision=0;
    std::array<Part,6> Parts{};
    double PilotKg=0,PayloadKg=0,Efficiency=0,OpenSeconds=0;
    Vec PilotM{},PayloadM{};
    Profile Curve{};
};
struct Derived
{
    bool Valid=false;Rig R{};
    Vec CenterM{},InertiaKgM2{};
    double RatingN=0,RootMomentNm=0;
};
inline Derived Derive(const Assembly& A)
{
    const auto In=[](double x,double l,double h){return std::isfinite(x)&&x>=l&&x<=h;};
    if(!A.World||!A.Id||!A.Revision||!In(A.PilotKg,30,150)||!In(A.PayloadKg,0,80)||
       !A.PilotM.Finite(5)||!A.PayloadM.Finite(5)||!In(A.Efficiency,.3,1)||!In(A.OpenSeconds,.3,5))return {};
    std::array<const Part*,6> Roles{};
    double Mass=A.PilotKg+A.PayloadKg;Vec Moment=A.PilotM*A.PilotKg+A.PayloadM*A.PayloadKg;
    double Rating=1e9,Root=1e9;
    for(std::size_t I=0;I<A.Parts.size();++I){
        const auto& P=A.Parts[I];const auto K=static_cast<std::size_t>(P.Role);
        if(!P.Id||P.Id==A.Id||K>=Roles.size()||Roles[K]||!In(P.Kg,.01,50)||
            !P.CenterM.Finite(20)||!P.InertiaKgM2.Finite(1e4)||P.InertiaKgM2.x<0||P.InertiaKgM2.y<0||P.InertiaKgM2.z<0||
            !In(P.SpanM,0,20)||!In(P.AreaM2,0,35)||!In(P.RatedN,100,1e6)||!In(P.RatedMomentNm,10,1e6))return {};
        for(std::size_t J=0;J<I;++J)if(A.Parts[J].Id==P.Id)return {};
        Roles[K]=&P;Mass+=P.Kg;Moment=Moment+P.CenterM*P.Kg;Rating=std::min(Rating,P.RatedN);
        if(P.Role==PartRole::LeftSpar||P.Role==PartRole::RightSpar)Root=std::min(Root,P.RatedMomentNm);
    }
    const auto Span=Roles[0]->SpanM+Roles[1]->SpanM;
    if(std::abs(Roles[0]->SpanM-Roles[1]->SpanM)>.03||std::abs(Span-Roles[2]->SpanM)>.03)return {};
    Derived D;D.R={Mass,Roles[2]->AreaM2,Span,A.Efficiency,A.OpenSeconds,A.Curve};
    if(!ValidRig(D.R))return {};
    D.CenterM=Moment*(1./Mass);D.RatingN=Rating;D.RootMomentNm=Root;
    const auto Add=[&](double Kg,Vec Position,Vec Inertia){
        const auto O=Position-D.CenterM;
        D.InertiaKgM2=D.InertiaKgM2+Inertia+Vec{Kg*(O.y*O.y+O.z*O.z),Kg*(O.x*O.x+O.z*O.z),Kg*(O.x*O.x+O.y*O.y)};
    };
    Add(A.PilotKg,A.PilotM,{});Add(A.PayloadKg,A.PayloadM,{});
    for(const auto& P:A.Parts)Add(P.Kg,P.CenterM,P.InertiaKgM2);
    D.R.RollResponse=std::clamp(std::sqrt(60./std::max(1.,D.InertiaKgM2.x)),.35,1.8);
    D.Valid=true;return D;
}
enum class Archetype:std::uint8_t{Sparrow,Albatross,Peregrine};
inline Assembly Example(Archetype T)
{
    double Span=7.6,Area=13.5,SparKg=3,Strength=2200,Root=2300,Eff=.86,Open=1.05;
    if(T==Archetype::Albatross){Span=10;Area=14.5;SparKg=4.4;Strength=2600;Root=4000;Eff=.82;Open=1.35;}
    if(T==Archetype::Peregrine){Span=8;Area=10;SparKg=5;Strength=4200;Root=5000;Eff=.74;Open=1.25;}
    Assembly A;A.World=1;A.Id=100+static_cast<unsigned>(T);A.Revision=1;A.PilotKg=76;A.PayloadKg=3;
    A.PilotM={0,0,-.75};A.PayloadM={-.25,0,-.55};A.Efficiency=Eff;A.OpenSeconds=Open;A.Curve=StockRig().Curve;
    // Sparrow: actual larger sail/chord and a cambered cloth profile for
    // lower wing loading and attached-flow low-speed lift. Other rigs retain
    // their original profiles; the geometry consumes the same cloth area.
    if(T==Archetype::Sparrow){A.Curve.StallRad=.28;A.Curve.Points[3]={0,.15,.030};A.Curve.Points[4]={.20,1.30,.042};A.Curve.Points[5]={.28,1.65,.072};A.Curve.Points[6]={.45,.86,.25};}
    A.Parts={{{1,PartRole::LeftSpar,SparKg,Span/2,0,Strength,Root,{0,-Span/4,0},{SparKg*Span*Span/48,0,SparKg*Span*Span/48}},
             {2,PartRole::RightSpar,SparKg,Span/2,0,Strength,Root,{0,Span/4,0},{SparKg*Span*Span/48,0,SparKg*Span*Span/48}},
             {3,PartRole::Cloth,.34*Area,Span,Area,Strength,Root,{.1,0,0},{Area*Span*Span*.34/12,0,Area*Span*Span*.34/12}},
             {4,PartRole::Hinge,2,0,0,Strength,Root,{0,0,0},{}},
             {5,PartRole::Brace,1.2,0,0,Strength,Root,{0,0,-.2},{}},
             {6,PartRole::Harness,2,0,0,Strength,Root,{0,0,-.5},{}}}};
    return A;
}
struct StructuralMargin{bool Valid=false;double RootBendNm=0,ForceMargin=0,BendMargin=0;};
// Uniform distributed-load approximation, no claim about real material
// failure, dynamic joints, or torsion. Values support in-game diagnostics.
inline StructuralMargin LoadMargin(const Derived& D,double LoadN)
{
    if(!D.Valid||!std::isfinite(LoadN)||LoadN<=0||LoadN>1e6||D.RatingN<=0||D.RootMomentNm<=0)return {};
    const auto Bend=LoadN*D.R.SpanM/8.;
    return {true,Bend,D.RatingN/LoadN,D.RootMomentNm/Bend};
}
struct PolarPoint{
    bool Valid=false;double SpeedMs=0,SinkMs=0,Ratio=0,CL=0,CD=0,AlphaRad=0;
};
// Steady force equilibrium at a forward, attached trim point.
inline PolarPoint PolarAt(const Rig& R,double Density,double Alpha)
{
    if(!ValidRig(R)||!std::isfinite(Density)||Density<.3||Density>1.6||
       !std::isfinite(Alpha)||Alpha<-.15||Alpha>R.Curve.StallRad)return {};
    const auto C=Evaluate(R.Curve,Alpha);
    if(C.CL<=.05)return {};
    const auto CD=C.CD+(R.Curve.TotalDrag?0:C.CL*C.CL/(Pi*R.Efficiency*(R.SpanM*R.SpanM/R.AreaM2)));
    const auto Ratio=C.CL/CD,Gamma=std::atan2(CD,C.CL);
    const auto Speed=std::sqrt(2*R.MassKg*Gravity/(Density*R.AreaM2*std::hypot(C.CL,CD)));
    return {true,Speed,Speed*std::sin(Gamma),Ratio,C.CL,CD,Alpha};
}
struct PolarSummary
{
    bool Valid=false;
    double BestRatio=0,BestSpeedMs=0,BestSinkMs=0,MinSinkMs=0,MinSinkSpeedMs=0,StallSpeedMs=0;
};
inline PolarSummary ComparePolar(const Rig& R,double Density)
{
    if(!ValidRig(R)||!std::isfinite(Density)||Density<.3||Density>1.6)return {};
    PolarSummary P;P.MinSinkMs=std::numeric_limits<double>::infinity();
    double MaxCL=0;
    for(int I=0;I<=300;++I){
        const auto Alpha=-.05+(R.Curve.StallRad+.05)*I/300.;
        const auto C=PolarAt(R,Density,Alpha);
        if(!C.Valid)continue;
        if(C.Ratio>P.BestRatio){P.BestRatio=C.Ratio;P.BestSpeedMs=C.SpeedMs;P.BestSinkMs=C.SinkMs;}
        if(C.SinkMs<P.MinSinkMs){P.MinSinkMs=C.SinkMs;P.MinSinkSpeedMs=C.SpeedMs;}
        MaxCL=std::max(MaxCL,C.CL);
    }
    if(MaxCL<=0||!std::isfinite(P.MinSinkMs))return {};
    P.StallSpeedMs=std::sqrt(2*R.MassKg*Gravity/(Density*R.AreaM2*MaxCL));P.Valid=true;return P;
}
}

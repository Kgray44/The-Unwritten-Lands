#pragma once
#include "Shot.h"
#include "../Verdant/Arbor/BowerBand.h"

// Height guidance on the first sighted cylindrical member. This result
// cannot be passed to a line or grant. The original launch and both live
// collision channels remain mandatory, including on a height match.
namespace Tether::StemSight
{
struct Reading
{
    Cue Hint=Cue::None;
    double StrikeCm=0.,BandLowCm=0.,BandHighCm=0.;
};

// Local world cm. The origin is on the physical capsule axis at pivot
// height, +Z up. The sphere hits sooner than the centre of the sight ray.
inline Reading Range(unsigned Form,unsigned Slot,bool Slope,double Scale,
                     Point Tip,Point Target,double Gravity,double UsableM)
{
    namespace Band=Verdant::Arbor::BowerBand;
    using Ingenuity::Flex::ContactDetail::FiniteCm;
    if (!FiniteCm(Scale) || Scale<=0. || !FiniteCm(Tip) || !FiniteCm(Target) ||
        !FiniteCm(Gravity) || Gravity>0. || Gravity< -4000. ||
        !FiniteCm(UsableM) || UsableM<=0. || UsableM>10000.) return {};
    if (Form!=202 || Slot!=1 || Slope) return {Cue::Other};
    const double Radius=Band::Radius*Scale;
    if (std::abs(std::hypot(Target.X,Target.Y)-Radius)>.1) return {};
    // Nominal model with the host's base registration budget. Actual
    // pose error and support are checked separately on the physical hit.
    const auto Fit=Band::Measure(Form,Slot,Slope,Scale,(Band::Bottom+Band::Top)*.5*Scale,.20,1.);
    if (!Fit) return {Cue::Other};
    const Point Delta=Target-Tip;
    const double ReachCm=100.*UsableM;
    if (Delta.Size()<20.) return {Cue::StepBack};
    if (Delta.Size()>ReachCm+FShot::RadiusCm) return {Cue::Nearer};
    const Point Aim=FShot::LowArc(Delta,{0.,0.,Gravity},ReachCm);
    if (Aim.Size()<1.e-6) return {};
    const Point V=Aim*(FShot::SpeedCmS/Aim.Size());
    const double Speed2=V.X*V.X+V.Y*V.Y;
    const double ToAxis=-(Tip.X*V.X+Tip.Y*V.Y);
    const double Outer=Radius+FShot::RadiusCm;
    const double Gap=Tip.X*Tip.X+Tip.Y*Tip.Y-Outer*Outer;
    const double Disc=ToAxis*ToAxis-Speed2*Gap;
    if (Gap<=0.) return {Cue::StepBack};
    if (!(Speed2>0. && ToAxis>0. && Disc>0.)) return {Cue::FaceTrunk};
    const double Time=Gap/(ToAxis+std::sqrt(Disc));
    const Point At=Tip+V*Time+Point{0.,0.,.5*Gravity*Time*Time};
    const Point Normal{At.X/Outer,At.Y/Outer,0.};
    const Point Incoming=V+Point{0.,0.,Gravity*Time};
    if (Incoming.Dot(Normal)>-.10*Incoming.Size()) return {Cue::FaceTrunk};
    const double Length=(At-Normal*FShot::RadiusCm-Tip).Size();
    if (Length>ReachCm) return {Cue::Nearer};
    if (Length<75.) return {Cue::StepBack};
    // The arc chord sampled at 120 Hz may undershoot the exact parabola
    // by at most |g| dt^2/8. Keep that margin at the lower edge.
    const double Low=Fit->LowCm-Gravity*FShot::Step*FShot::Step*.125,High=Fit->HighCm;
    const auto Direction=At.Z<Low ? Cue::Higher : At.Z>High ? Cue::Lower :
        At.Z<=Tip.Z ? Cue::StepBack : Cue::Band;
    return {Direction,At.Z,Low,High};
}
}

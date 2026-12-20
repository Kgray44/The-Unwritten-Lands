#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Coverage of two bubble cores in the same coordinate frame. Silhouettes
// may touch without blending. Fade the contribution to zero at the rim.
inline float BubbleCoverage(double DistanceSq,double SumRadii)
{
    const double Limit=SumRadii*SumRadii;
    if (!(DistanceSq>=0. && DistanceSq<Limit)) return 0.f;
    const double T=1.-DistanceSq/Limit;
    return float(T*T*(3.-2.*T));
}

// Use the original opacities on both sides. Two coincident 47% patches
// then composite close to one, including as either patch disappears.
inline float SharedBubbleAlpha(float Own,float Nearby)
{
    return Own/(1.f+1.65f*Nearby);
}

// Cosmetic response along an accepted wet path, in cm and seconds. Use
// the loss of elevation plus kinetic head to distinguish a breaking jet
// from a smooth turn or a drop converting its height into speed.
inline float RiffleFoam(float Previous,double DropCm,double BeforeSq,double AfterSq,double Dt)
{
    if (!(Dt>0. && Dt<=.2)) return Previous;
    // Midpoint to endpoint spans half the step. Both samples see the
    // same tide and weather. Integrate the response over the full step.
    const double Loss=2.*(DropCm+(BeforeSq-AfterSq)/1962.)/Dt;
    const double Moving=std::clamp((std::max(BeforeSq,AfterSq)-900.)/2700.,0.,1.);
    const double Target=Moving*std::clamp((Loss-3.)/6.,0.,1.);
    // Lift quickly. Leave the bubbles on the same advected parcel as
    // it coasts through the pool. No additional surface probes or quads.
    const double Rate=Target>Previous ? 12. : 2.5;
    return float(Target+(Previous-Target)*std::exp(-Rate*Dt));
}

// Scale the four existing stream patches about their own wet centres.
// The paired fragments trade length as the parent turns. Preserve more
// coverage in a breaking jet than in a smooth glide.
struct FoamPatch
{
    double Along,Across,Density;
};
inline FoamPatch Fragment(int piece,double skew,double split,double riffle)
{
    const double pulse=.55*skew+.45*split;
    const double crest=std::clamp(riffle,0.,1.);
    switch (piece)
    {
    case 0: return {.78+.08*pulse+.10*crest, .98, .84+.12*crest};
    case 1: return {.48-.13*pulse+.12*crest, .80-.10*split, .61-.15*pulse+.16*crest};
    case 2: return {.66+.14*pulse+.08*crest, .91+.08*skew, .83+.10*pulse+.06*crest};
    default:return {.44-.09*pulse+.08*crest, .72-.14*skew, .66-.12*pulse+.08*crest};
    }
}

// Expected groups per second per immersed leg. Slip is in m/s.
inline double SheddingRate(double slip,double weight,double density)
{
    const double run=std::clamp((slip-.08)/.85,0.,1.);
    return run*(2.-run)*std::clamp(weight,0.,1.)*std::clamp(density,0.,1.)*9.;
}

// Surface tracers only. Apply a cylinder's local disturbance in the moving
// leg frame, then return to world velocity. All lengths in cm, time in s.
inline bool SkirtLeg(double x,double y,double radius,double slipX,double slipY,
                     double weight,double& vx,double& vy)
{
    if (weight<=0. || radius<=0.) return true;
    const double rr=x*x+y*y,r2=radius*radius;
    if (rr>=25.*r2) return true;
    if (rr<r2) return false;
    const double fade=std::min(1.,(25.-rr/r2)/16.);
    const double gain=weight*fade*r2/rr;
    const double twiceNormal=2.*(x*slipX+y*slipY)/rr;
    vx+=gain*(slipX-x*twiceNormal);
    vy+=gain*(slipY-y*twiceNormal);
    return true;
}
}

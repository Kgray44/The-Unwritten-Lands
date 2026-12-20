#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

// Only for a separate hard planar face on a stationary unscaled cliff.
// Pass the *geometric* outward unit normal in world space. The survey
// component has translation only. Never apply to the soft terrain grid.
namespace Verdant::Aesthetica::FallFacet
{
struct Binding
{
    double Tx,Ty,Tz;
    bool FlipY;
    float BankY;                      // UV1 = (0,BankY) across the whole plane.
    std::uint8_t R=33,G=29,B=26,A=0;  // Linear bytes, alpha is sand.
};

// The F4B bend is conditioned near upright but can fold under the lip.
// On a return, compare the ordinary rock chart's oriented area against
// the error budget. More than 0.35 gives <3:1 there. At Z <= -0.40
// retire the cliff chart before its low-weight sections can fold.
// Only switch across a real crease. Never interpolate per-triangle votes.
constexpr bool Return(double x,double y,double z)
{
    return z<=-.40 || (z<-.17 && z-.14*x+.19*y<=-.35);
}

inline std::optional<Binding> Bind(double x,double y,double z,double lowestAboveSeaM)
{
    if (!(std::isfinite(lowestAboveSeaM) && lowestAboveSeaM>=7. &&
          std::abs(x*x+y*y+z*z-1.)<=1.e-6)) return {};
    const bool back=Return(x,y,z);
    const bool cap=z>.79;
    // On uprights use the strike. No pole at +/-Y. F4B projects its
    // world gradient onto this same basis before writing a tangent normal.
    double tx=-y,ty=x,tz=0.;
    if (back || cap)
    {
        // Closest orthonormal frame to the flat rock UV gradients
        // U=(1,0,.14), V=(0,1,-.19). Project U + sign(det)*(V cross N).
        // The negative determinant of an underside reverses tangent Y.
        const double sign=back ? -1. : 1.;
        const double along=x+.14*z;
        tx=1.-x*along+sign*(z+.19*y);
        ty=-y*along-sign*.19*x;
        tz=.14-z*along-sign*x;
    }
    const double norm=std::sqrt(tx*tx+ty*ty+tz*tz);
    if (!(norm>1.e-6)) return {};
    // This is the same binary16-safe neutral value used by FallRock.
    // Above .0025 switches off the cliff, below .01 leaves soak off.
    // GroundWetness remains an independent material scalar in both paths.
    return Binding{tx/norm,ty/norm,tz/norm,back,back ? 21.f/8192.f : 0.f};
}
}

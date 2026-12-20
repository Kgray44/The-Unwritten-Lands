#pragma once
#include "Blade.h"
#include "Wrack.h"

namespace Verdant::Zephyr::WaterLanding
{
inline constexpr double Duration=.18;

inline bool Natural(const Flake& f)
{
    return f.CrownSeat && f.CrownSeat<=4 && f.Parent && !f.ArrivedByWater && !f.Lifted &&
           (f.Type==Kind::Maple || f.Type==Kind::Birch);
}

// Include the pivot. Smaller drawn blades stay inside the full support
// bound, even when the camera fades them out at the edge of the pool.
inline double Low(const std::array<Vertex,Stride>& fan,V pivot,V up)
{
    double low=0.;
    for (const auto& vertex:fan)
    {
        const V d=vertex.Point-pivot;
        low=std::min(low,d.X*up.X+d.Y*up.Y+d.Z*up.Z);
    }
    return low;
}

inline void Settle(Flake& f,const Surface& s)
{
    if (!f.WetFold && (f.State!=Phase::Air || !s.WoodedBank))
    {
        Wrack::Settle(f,s);
        return;
    }
    const bool eligible=s.Water && s.Creek && s.WoodedBank && Natural(f) &&
        s.Depth>0. && std::isfinite(s.Depth) && std::isfinite(s.Height) &&
        s.Normal.Z>.7 && std::abs(s.Normal.Squared()-1.)<.001;
    // Only entry needs the deeper wash. Keep rolling through thinner
    // water until Wrack actually strands the leaf.
    const bool falling=eligible && s.Depth>.005 && f.State==Phase::Air && f.Landed==0.;
    if (falling)
    {
        const double z=s.Height+.005;
        const double gap=(f.P.Z-z)*s.Normal.Z;
        // Only evaluate a full fan within one blade length of the water.
        if (gap>0. && gap<=f.Length && gap+Low(Blade(f,1.),f.P,s.Normal)<=0.)
            f.P.Z=z;
    }
    Wrack::Settle(f,s);
    f.WetFold=eligible && f.State==Phase::Float && (falling || f.WetFold) &&
              f.Age-f.Landed<Duration;
}

inline std::array<Vertex,Stride> Draw(const Flake& f,double scale,Sunbeam beam={})
{
    if (!f.WetFold || f.State!=Phase::Float || f.Age-f.Landed>=Duration)
        return Blade(f,scale,beam);
    // Keep the last airborne roll and pitch. Yaw, current and the new
    // surface normal still follow the creek during the short roll-down.
    const double t=1.-Coast::Ramp(0.,Duration,f.Age-f.Landed);
    auto pose=f;
    pose.State=Phase::Air;
    pose.Age=f.Landed;
    pose.Up=(f.Up*(1.-t)+V{0.,0.,t}).Unit();
    auto fan=Blade(pose,scale,beam,t);
    const double lift=-Low(fan,f.P,f.Up)/f.Up.Z;
    for (auto& vertex:fan) vertex.Point.Z+=lift;
    return fan;
}
}

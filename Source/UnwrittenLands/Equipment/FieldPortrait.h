#pragma once

#include <algorithm>
#include <cmath>

namespace FieldKit
{
// The fitted portrait material rotates each iris about these pivots in
// local centimetres. They approximate the plane of the eyes, not a cornea.
struct PortraitPlane
{
    static constexpr double Front=7.84,Side=3.046,Height=4.119;
    struct Eye { double Depth,MissSquared; };

    // Pick by distance from the centre ray. Within a 2 mm ambiguity band
    // prefer the nearer eye so that a centred three-quarter view is stable.
    static int Select(Eye A,Eye B,double Facing,double Focal,double Limit)
    {
        if (!(Facing>=.45 && Facing<=1.000001 && Focal>=24. && Focal<=200. &&
            Limit>30. && std::isfinite(Limit))) return -1;
        auto Visible=[&](Eye Point)
        {
            if (!(Point.Depth>=30. && Point.Depth<Limit && Point.MissSquared>=0.)) return false;
            const double Width=Point.Depth*36./Focal;
            const double Radius=std::min(4.,.045*Width);
            return Width<=1200. && Point.MissSquared<=Radius*Radius;
        };
        if (!Visible(A)) return Visible(B) ? 1 : -1;
        if (!Visible(B)) return 0;
        if (std::abs(std::sqrt(A.MissSquared)-std::sqrt(B.MissSquared))<=.2)
            return B.Depth<A.Depth ? 1 : 0;
        return B.MissSquared<A.MissSquared ? 1 : 0;
    }
};
}

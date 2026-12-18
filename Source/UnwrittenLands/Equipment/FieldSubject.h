#pragma once
#include <cmath>
#include <algorithm>

namespace FieldKit
{
// Camera-space centimetres. U and V are signed offsets as a fraction of the
// complete picture width, independent of the UI scale and display resolution.
struct SubjectRay
{
    double Depth=0., U=0., V=0.;
    // A centre hit can veto acquisition. Once following, a twig crossing
    // the centre may miss the animal entirely. Test its own ray separately.
    bool Eligible(bool Following,double Centre) const
    {
        return Depth>0. && (Following || Depth<Centre);
    }
    static SubjectRay Project(double Forward,double Right,double Up,double Radius,
                              double Focal,double Aspect,bool Following)
    {
        if (!(Forward>=30. && Forward<=25000. && Radius>0. && Radius<=1000. &&
              Focal>=24. && Focal<=200. && Aspect>0. && Aspect<16.) ||
            !std::isfinite(Right) || !std::isfinite(Up)) return {};
        const double Width=Forward*36./Focal;
        const double U=Right/Width,V=-Up/Width;
        // Acquire only a centre hit. Hold a moving subject within a small
        // compositional margin, even between samples at the long end.
        const double Limit=Following ? .12 : std::min(.045,Radius/Width);
        if (U*U+V*V>Limit*Limit || std::abs(V)*Aspect>.42) return {};
        return {Forward,U,V};
    }
};
}

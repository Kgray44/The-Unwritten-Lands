#pragma once
#include "Strand.h"

namespace Ingenuity::LineV1
{
// Optional perspective presentation for a 1 mm reference cord. The caller
// supplies target full width in pixels * tan(horizontal half FOV) / pixels
// across the view. Both the floor and its cap scale with installed diameter.
// Only tube vertices use this hint. Never feed it back to Strand or Drive.
struct MeshView
{
    Flex::Point EyeWorldCm{},Forward{};
    double RadiusPerDepth=0.,MaxRadiusCm=0.;

    double DrawRadius(double PhysicalCm,Flex::Point Origin,Flex::Point Node) const
    {
        using Flex::ContactDetail::FiniteCm;
        if (!(RadiusPerDepth>0.) || !FiniteCm(RadiusPerDepth) || RadiusPerDepth>.05 ||
            !FiniteCm(MaxRadiusCm) || MaxRadiusCm<=0. || !FiniteCm(Forward) ||
            std::abs(Forward.Dot(Forward)-1.)>1.e-4 || !FiniteCm(Origin-EyeWorldCm) ||
            !FiniteCm(Node)) return PhysicalCm;
        const double Depth=(Origin-EyeWorldCm+Node).Dot(Forward);
        const double Reference=std::min(Depth*RadiusPerDepth,MaxRadiusCm);
        return std::max(PhysicalCm,std::min(5.,PhysicalCm*(Reference/.05)));
    }
};
}

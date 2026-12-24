#pragma once
#include <cmath>

namespace WildwoodStudio
{
// All elevations are world centimetres. A successful authoritative mesh
// sample is the square domain admission; no legacy circular coast or sea datum.
struct FShorePosition
{
    bool SampleValid=false;
    double FloorZ=0.,FeetZ=0.;
    bool Wet=false;
    double MeanSurfaceZ=0.;
    double WadeLimitCm=145.;
    bool Safe() const
    {
        return SampleValid&&std::isfinite(FloorZ)&&std::isfinite(FeetZ)&&
            std::isfinite(WadeLimitCm)&&WadeLimitCm>0.&&FeetZ>FloorZ-WadeLimitCm&&
            (!Wet||(std::isfinite(MeanSurfaceZ)&&FeetZ>MeanSurfaceZ-WadeLimitCm));
    }
    bool DryGrounded(bool Walking,bool ActualFloor,double NormalZ) const
    {
        return Safe()&&!Wet&&Walking&&ActualFloor&&std::isfinite(NormalZ)&&NormalZ>.84&&
            FeetZ>=FloorZ-5.;
    }
};
}

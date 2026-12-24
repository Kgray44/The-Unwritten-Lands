#include "../../Source/UnwrittenLands/WildwoodStudio/StudioShoreAuthority.h"
#include <cassert>
#include <limits>

int main()
{
    using WildwoodStudio::FShorePosition;
    // Actual previously rejected corner -200,168m lies beyond the legacy
    // 256m*0.98 circle but inside the exact square terrain's valid domain.
    const double X=-200.,Y=168.;
    assert(X*X+Y*Y>256.*.98*256.*.98);
    FShorePosition Corner{true,5829.2,5848.5,false,0.,145.};
    assert(Corner.Safe()&&Corner.DryGrounded(true,true,.86));
    assert(!Corner.DryGrounded(false,true,.86));
    assert(!Corner.DryGrounded(true,false,.86));
    assert(!Corner.DryGrounded(true,true,.83));
    auto P=Corner;P.SampleValid=false;assert(!P.Safe());
    P=Corner;P.FeetZ=P.FloorZ-145.;assert(!P.Safe());
    P=Corner;P.Wet=true;P.MeanSurfaceZ=P.FeetZ+144.;assert(P.Safe()&&!P.DryGrounded(true,true,.95));
    P.MeanSurfaceZ=P.FeetZ+145.;assert(!P.Safe());
    P=Corner;P.FloorZ=-500.;P.FeetZ=-498.;assert(P.Safe()&&P.DryGrounded(true,true,1.));
    P.FeetZ=std::numeric_limits<double>::quiet_NaN();assert(!P.Safe());
    P=Corner;P.Wet=true;P.MeanSurfaceZ=std::numeric_limits<double>::infinity();assert(!P.Safe());
}

#include "../../Source/UnwrittenLands/CompassNative/Measurements.h"
#include <cassert>
#include <limits>
using namespace CompassNative::Measurement;
int main()
{
    const Profile Defaults;
    assert(Defaults.AltitudeText(11.8)=="11.8 m  /  39 ft ASL");
    assert(Defaults.DistanceText(-2.5,1,true)=="-2.5 m");
    assert(Defaults.DistanceText(15,0)=="15 m");
    assert(Defaults.SmallDepthText(42)=="42 cm");
    assert(Defaults.FieldSpeedText(6.3,1)=="6.3 m/s");
    assert(Defaults.FlightSpeedText(12.5)=="12.5 m/s");
    assert(Defaults.VerticalText(-1.4)=="-1.4 m/s");
    assert(Defaults.VerticalText(1.4)=="+1.4 m/s");
    assert(Defaults.LiftText(500)=="500 N");
    Profile Imperial;Imperial.Alt=Altitude::Feet;Imperial.FieldLength=Length::Imperial;
    Imperial.FieldSpeed=Speed::MilesPerHour;Imperial.FlightSpeed=Speed::Knots;
    Imperial.FlightVertical=Vertical::FeetPerMinute;Imperial.FlightForce=Force::PoundsForce;
    assert(Imperial.AltitudeText(11.8)=="39 ft ASL");
    assert(Imperial.DistanceText(15,0)=="49 ft");
    assert(Imperial.SmallDepthText(2.54)=="1 in");
    assert(Imperial.FieldSpeedText(.44704*10,1)=="10.0 mph");
    assert(Imperial.FlightSpeedText(1852./3600.*20)=="20.0 kn");
    assert(Imperial.VerticalText(.3048*60/60)=="+60 ft/min");
    assert(Imperial.VerticalText(-.3048*60/60)=="-60 ft/min");
    assert(Imperial.LiftText(Compass::Units::Pound*Compass::Units::StandardGravity*20)=="20 lbf");
    Profile Metric;Metric.Alt=Altitude::Metres;Metric.FieldSpeed=Speed::KilometresPerHour;
    assert(Metric.AltitudeText(11.8)=="11.8 m ASL");
    assert(Metric.FieldSpeedText(10,1)=="36.0 km/h");
    assert(Format(1,"m/s","ft",1)=="unavailable");
    assert(Defaults.AltitudeText(std::numeric_limits<double>::infinity())=="unavailable");
    assert(Defaults.FieldSpeedText(std::numeric_limits<double>::quiet_NaN(),2)=="unavailable");
    unsigned Count=0;
    for(unsigned A=0;A<3;++A)for(unsigned L=0;L<2;++L)
    for(unsigned S=0;S<4;++S)for(unsigned F=0;F<4;++F)
    for(unsigned V=0;V<2;++V)for(unsigned W=0;W<2;++W)
    {
        Profile P{Altitude(A),Length(L),Speed(S),Speed(F),Vertical(V),Force(W)};
        const auto Read=Profile::Decode(P.Encode());assert(Read&&*Read==P);
        assert(!P.AltitudeText(11.8).empty()&&!P.FieldSpeedText(6.3,1).empty()&&!P.FlightSpeedText(12.5).empty());
        assert(!P.DistanceText(15,0).empty()&&!P.SmallDepthText(20).empty()&&!P.VerticalText(1.4).empty()&&!P.LiftText(500).empty());
        ++Count;
    }
    assert(Count==384);
    for(const auto* Bad:{"","measurements-v2:0,0,0,0,0,0","measurements-v1:3,0,0,0,0,0", "measurements-v1:0,2,0,0,0,0",
        "measurements-v1:0,0,4,0,0,0","measurements-v1:0,0,0,4,0,0", "measurements-v1:0,0,0,0,2,0","measurements-v1:0,0,0,0,0,2",
        "measurements-v1:0,0,0,0,0", "measurements-v1:0,0,0,0,0,0\n","measurements-v1:0;0,0,0,0,0", "measurements-v1:0,0,0,0,0,z"})
        assert(!Profile::Decode(Bad));
    Profile Invalid;Invalid.FieldSpeed=Speed(42);assert(!Invalid.Valid()&&Invalid.Encode().empty());
}

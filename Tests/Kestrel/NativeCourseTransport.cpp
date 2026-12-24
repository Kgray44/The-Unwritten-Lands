#include "../../Source/UnwrittenLands/Kestrel/NativeCourseTransport.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace Kestrel;
int main()
{
    // Reproduce the magnitude/directions actually logged in packaged335
    // around its abrupt native redirection (rounded surrounding telemetry,
    // not an assertion that these were exact adjacent CMC substep samples).
    const Vec before{-6.10,-14.47,-5.56},after{-2.86,.96,-2.40};
    const Attitude wing{-114.773*Pi/180.,-.22,.0};
    const auto actual=TransportNativeCourse(wing,before,after,1./60.,12.,false);
    assert(actual.Applied);
    assert(std::abs(actual.DeltaYaw)>80.*Pi/180.);
    assert(std::abs(actual.ResultError-actual.PriorError)<1.e-12);
    assert(std::abs(actual.ResultError)<3.*Pi/180.);
    assert(actual.Wing.Pitch==wing.Pitch&&actual.Wing.Bank==wing.Bank);
    // Existing heading error is not silently erased to satisfy a gate.
    const auto skewed=TransportNativeCourse({wing.Yaw+.5,wing.Pitch,.3},before,after,1./60.,12.,false);
    assert(skewed.Applied&&std::abs(skewed.ResultError-skewed.PriorError)<1.e-12&&std::abs(skewed.ResultError)>.4);
    // Validated contact can sharply redirect actual velocity without the
    // speed-loss pattern. Unattested high-turn free-air motion still cannot.
    assert(TransportNativeCourse({0.,.1,.2},{12,0,-2},{0,11,-2},1./60.,4.,true).Applied);
    assert(!TransportNativeCourse({0.,.1,.2},{12,0,-2},{0,11,-2},1./60.,4.,false).Applied);
    for(double yaw:{.001,.03,.15,.24}){
        const Vec turn{12*std::cos(yaw),12*std::sin(yaw),-2};
        assert(!TransportNativeCourse({0.,.1,.2},{12,0,-2},turn,1./60.,4.,false).Applied);
        assert(!TransportNativeCourse({0.,.1,.2},{12,0,-2},turn,1./60.,4.,true).Applied);
    }
    for(double age:{0.,.45,.7,1.05,1.39})
        assert(!TransportNativeCourse(wing,before,after,1./60.,age,true).Applied);
    assert(!TransportNativeCourse(wing,before,{-.1,.1,-2},1./60.,4.,true).Applied);
    assert(!TransportNativeCourse(wing,{1,1,-2},after,1./60.,4.,true).Applied);
    assert(!TransportNativeCourse(wing,before,after,.3,4.,true).Applied);
    assert(!TransportNativeCourse(wing,before,{std::numeric_limits<double>::quiet_NaN(),1,0},1./60.,4.,true).Applied);
    // Crossing the signed angle seam is not a large apparent turn.
    assert(!TransportNativeCourse({3.13,0,0},{-12,.15,-1},{-10,-.15,-1},1./60.,4.,false).Applied);
    std::cout<<"PASS native course discontinuity transport, preserve heading relation/pitch/bank, ordinary turns and launch grace\n";
}

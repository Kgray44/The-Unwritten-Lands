#include "../../Source/UnwrittenLands/WildwoodStudio/BermudaPlanFingerprint.h"
#include <cassert>
#include <iostream>
int main()
{
    namespace F=WildwoodStudio::Ecology::BermudaPlanFingerprint;
    namespace M=WildwoodStudio::Ecology::BermudaMicroPatch;
    M::Seat A{},B{};A.Pose.Id=1;A.Pose.X=2.;A.Variant=3;A.Roots=12;A.Triangles=30;
    B=A;B.Pose.Id=2;B.Pose.NX=.25;
    const auto Base=F::Seats({A,B});
    assert(Base==F::Seats({B,A})&&Base!=F::Seats({A}));
    auto C=B;C.Pose.Z=1.e-12;assert(Base!=F::Seats({A,C}));
    C=B;C.Pose.NY=.00000001;assert(Base!=F::Seats({A,C}));
    C=B;++C.Roots;assert(Base!=F::Seats({A,C}));
    C=B;++C.Triangles;assert(Base!=F::Seats({A,C}));
    C=B;++C.Variant;assert(Base!=F::Seats({A,C}));
    assert(F::Ids({1,2})==F::Ids({2,1})&&F::Ids({1,2})!=F::Ids({1}));
    std::cout<<"Exact unrounded placement fingerprint and resident identity PASS\n";
}

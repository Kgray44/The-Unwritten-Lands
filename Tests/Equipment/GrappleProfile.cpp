#include "GrappleProfile.h"
#include <cassert>
#include <limits>
int main()
{
    // Reconstructed parent face near the Wildwood shelf, not a live claim.
    using GrappleGround::Profile;
    const Profile Edge{.363,.87,.45,-48.1,11.6,33.6,12.,11.};
    assert(Edge.Seats());
    auto Actual=Edge;
    Actual.Bedrock=.22853;
    assert(!Actual.Seats());
    const Profile Adjacent{.29,.87,.4,-48.,12.6,33.6,14.9,7.5};
    assert(Adjacent.Seats());
    auto P=Edge; P.Fore=-33.6; assert(!P.Seats());
    P=Edge; P.Heel=17.; P.Back=57.8; assert(!P.Seats());
    P=Edge; P.Left=29.; assert(!P.Seats());
    P=Edge; P.Right=-9.; assert(!P.Seats());
    P=Edge; P.Approach=-.5; assert(!P.Seats());
    P=Edge; P.NormalZ=.99; assert(!P.Seats());
    P=Edge; P.Bedrock=.08; assert(!P.Seats());
    P=Edge; P.Fore=std::numeric_limits<double>::quiet_NaN(); assert(!P.Seats());
}

// Standalone C++17. Contact geometry only, not a collision scene.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerSupport.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace ExplorerSeat;
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    assert(!Slope(Bad) && !Slope(.84) && Slope(1.) && Slope(MinUp));
    assert(Dry(false,Bad,0.) && Dry(true,-1.,0.) && !Dry(true,-.99,0.) && !Dry(true,Bad,0.));
    for (const Spot& P : Sites)
        assert(P.X>=-52. && P.X<=72. && std::abs(P.Y)<=38.);
    for (double Grade : {0.,.148,.24,.4,.55})
    {
        const double Z=1./std::hypot(1.,Grade);
        const double Centre=CapsuleHeight(90.,42.,Z);
        assert(Slope(Z) && std::abs((Centre-48.)*Z-42.)<1.e-8);
        Bedding Bed;
        assert(Bed.Fit());
        for (double P:Bed.Pitch) assert(P==0.);
    }
    Bedding Foot;
    Foot.Offset[Hip]=.25;
    Foot.Offset[LeftHeel]=-1.;
    Foot.Offset[LeftTread]=.5;
    Foot.Offset[RightHeel]=2.;
    Foot.Offset[RightTread]=1.;
    Foot.Offset[Wrist]=1.;
    Foot.Offset[Palm]=2.;
    assert(Foot.Fit() && Foot.Hand==1.25 && Foot.Heel[0]==-1.25 && Foot.Heel[1]==1.75);
    assert(Foot.Pitch[0]>4. && Foot.Pitch[1]<-3.);
    for (int I=0;I<Count;++I)
    {
        Bedding Missing,Step,Ledge;
        Missing.Offset[I]=Bad;
        Step.Offset[I]=18.;
        Ledge.Offset[I]=-35.;
        assert(!Missing.Fit() && !Step.Fit() && !Ledge.Fit());
    }
    Bedding Twist;
    Twist.Offset[LeftTread]=4.;
    assert(!Twist.Fit());
    Bedding Brace;
    Brace.Offset[Palm]=2.;
    assert(!Brace.Fit());
    return 0;
}
#endif

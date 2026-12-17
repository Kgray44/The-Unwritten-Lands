#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerSeat.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
void CheckTiming(int Hz)
{
    using namespace ExplorerSeat;
    double Previous=0.;
    int Held=0;
    for (int I=-1;I<=int(Duration)*Hz+1;++I)
    {
        const double T=double(I)/Hz;
        const Form Pose(Phase(T,Duration-T),T);
        assert(Pose.Drop>=0. && Pose.Drop<=1.);
        assert(std::abs(Pose.Drop-Previous)<1.2/Hz);
        assert(T<Duration*.5 ? Pose.Drop>=Previous : Pose.Drop<=Previous);
        if (T<0. || T>=Duration)
            assert(Pose.Drop==0. && Pose.Arm==0. && Pose.Brace==0.);
        if (T>=Down && T<=Duration-Up)
        {
            assert(Pose.Drop==1. && Pose.Arm==1. && Pose.Brace==1. && Pose.Lean==9.);
            assert(Pose.Heel[0]==1. && Pose.Heel[1]==1.);
            ++Held;
        }
        assert(Pose.Heel[1]>=Pose.Heel[0] && std::abs(Pose.Breath)<=1.);
        Previous=Pose.Drop;
    }
    assert(Held>=int(Hz*(Duration-Down-Up)));
}

void CheckLengths()
{
    using namespace ExplorerSeat;
    Reach R;
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    assert(!R.Solve(Bad,28.,27.) && !R.Solve(35.,28.,Bad));
    assert(!R.Solve(0.,40.,55.) && !R.Solve(29.,29.,0.));
    assert(Phase(Bad,Duration)==0. && Phase(Down,Bad)==0.);
    for (int A=24;A<=49;++A)
        for (int B=24;B<=49;++B)
            for (int D=1;D<=112;++D)
            {
                assert(R.Solve(A,B,D));
                assert(R.Height>0. && R.Length>std::abs(A-B) && R.Length<A+B);
                assert(std::abs(std::hypot(R.Along,R.Height)-A)<1.e-8);
                assert(std::abs(std::hypot(R.Length-R.Along,R.Height)-B)<1.e-8);
            }
}
}

int main()
{
    for (int Rate : {24,30,60,90,120,144}) CheckTiming(Rate);
    CheckLengths();
    std::puts("EMBODY_SEAT PASS six clocks and 75712 reaches");
}
#endif

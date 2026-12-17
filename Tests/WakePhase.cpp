#include "../Source/UnwrittenLands/CoastWake.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using Coast::WakePhase;
    for (int hz:{30,60,120,240})
    {
        WakePhase phase;
        double exact=0.;
        for(int frame=0;frame<1200*hz;++frame)
        {
            const double pace=(frame/hz)%3==0 ? .59 : (frame/hz)%3==1 ? .60 : 6.;
            phase.Advance(1./hz,pace);
            exact+=(1.7+std::min(pace,4.)*2.1)/hz;
            assert(phase.Angle>=0. && phase.Angle<WakePhase::Period);
            if (frame%hz==0)
                for(double f:{1.,1.61,2.3,.79,.98,1.86})
                    assert(std::abs(std::sin(phase.Angle*f)-std::sin(exact*f))<.00001);
        }
        const double previous=phase.Angle;
        phase.Advance(-1.,1.);
        phase.Advance(1.,std::numeric_limits<double>::quiet_NaN());
        assert(phase.Angle==previous);
        phase.Advance(1./hz,.60);
        const double step=std::remainder(phase.Angle-previous,WakePhase::Period);
        assert(std::abs(step-2.96/hz)<1.e-10);
        std::printf("PASS %d Hz 1200 s signed phase step %.6f rad\n",hz,step);
    }
}

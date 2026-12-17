#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldMechanism.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace FieldKit;
    for (int Hz : {24,30,60,90,120,165})
    {
        Mechanism M;
        assert(!M.Set(static_cast<Intent>(9)));
        assert(!M.Start(Phase::Capturing));
        M.Set(Intent::Raised);
        for (int I=0; I<Hz; ++I) M.Advance(1./Hz);
        assert(M.State==Phase::Viewing && M.Eye==1.);
        auto Request=M.Start(Phase::Capturing);
        assert(Request && !M.Start(Phase::Capturing));
        M.Set(Intent::Held);
        M.Advance(.1);
        double Current=M.Eye;
        M.Set(Intent::Raised);
        assert(M.Eye==Current && !M.Finish(Request));
        M.Advance(.4);
        auto Focus=M.Start(Phase::Focusing);
        assert(M.Finish(Focus) && !M.Finish(Focus));
        M.Interrupt();
        M.Interrupt();
        assert(!M.Lift && !M.Eye && !M.Finish(Request));
        for (int I=0; I<50000; ++I)
        {
            if (I%7==0) M.Set(Intent((I*31/17)%3));
            M.Advance(1./Hz);
            assert(M.Lift>=0. && M.Lift<=1. && M.Eye>=0. && M.Eye<=1.);
            assert(M.Eye==0. || M.Lift==1.);
        }
    }
    Optics Lens;
    assert(Lens.Valid() && std::abs(Lens.Degrees()-39.5977527)<1e-6);
    // Thin-lens infinity blur diameter for this starting focus distance.
    assert(Lens.Mm*Lens.Mm/(Lens.FStop*(Lens.FocusCm*10.-Lens.Mm))<.03);
    Lens.Mm=24.; assert(std::abs(Lens.Degrees()-73.7397953)<1e-5);
    Lens.Mm=200.; assert(std::abs(Lens.Degrees()-10.285529)<1e-5);
    Lens.FocusCm=std::numeric_limits<double>::quiet_NaN();
    assert(!Lens.Valid());
}
#endif

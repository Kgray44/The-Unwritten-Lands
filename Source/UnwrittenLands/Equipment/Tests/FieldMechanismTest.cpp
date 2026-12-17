#if !defined(UE_BUILD_DEVELOPMENT)
#include "../FieldMechanism.h"
#include "../FieldHistogram.h"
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
    ForegroundGate Window;
    using Decision=ForegroundGate::Decision;
    assert(Window.Sample(true,true)==Decision::Process);
    for (auto Request : {Intent::Held,Intent::Raised})
    {
        Mechanism M;
        M.Set(Request);
        M.Advance(0.,true);
        const auto Ticket=M.Start(Phase::Capturing);
        assert(Window.Sample(false,true)==Decision::Cancel);
        M.Interrupt();
        assert(M.State==Phase::Stowed && !M.Finish(Ticket));
        assert(Window.Sample(false,false)==Decision::Ignore);
        for (int I=0; I<100; ++I) assert(Window.Sample(true,true)==Decision::Ignore);
        assert(Window.Sample(false,true)==Decision::Ignore);
        assert(Window.Sample(true,false)==Decision::Ignore);
        assert(Window.Sample(true,true)==Decision::Process);
    }
    PrintHistogram Histogram;
    const uint8_t Colors[]={0,0,0,255, 255,255,255,0, 0,0,255,0, 0,255,0,1, 255,0,0,5, 1,1,1,255};
    assert(Histogram.ReadBGRA(Colors,sizeof Colors));
    assert(Histogram.Pixels==6 && Histogram.Saturated==4 && Histogram.Peak==2);
    assert(Histogram.Bins[0]==2 && Histogram.Bins[63]==1);
    assert(Histogram.Bins[13]==1 && Histogram.Bins[45]==1 && Histogram.Bins[4]==1);
    assert(!Histogram.ReadBGRA(Colors,sizeof Colors-1) && !Histogram.Pixels && !Histogram.Peak);
    assert(!Histogram.ReadBGRA(nullptr,4) && !Histogram.ReadBGRA(Colors,4ll*9*1024*1024+4));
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

// 034 Meadow visibility equations and synthetic, fixed operation costs.
// No timings in this file originate from a running game.
#include "MeadowReplay.h"
#include <cstdio>
#include <limits>
#include <set>
#include <string_view>
#include <vector>

#ifdef NDEBUG
#error Enable assertions
#endif

namespace
{
using namespace Unwritten::Meadow;
using namespace Unwritten::Meadow::Replay;

void Route(double Range,FCosts Costs,bool Paced,bool Coverage,int StepCm=72,bool Variable=false)
{
    FMeadow Scene;
    Scene.Settle({0.,0.,1.,0.},Range,Paced);
    int Over=0,Miss=0,PeakLeaving=0,PeakRemove=0,PeakLive=0,Adds=0,Removes=0,WaitTicks=0;
    double Worst=0.;
    int FarMiss=0,PeakFarMiss=0;
    for (int N=0;N<600;++N)
    {
        const int R=N%120;
        const FPose Eye{double(StepCm*std::min(R,120-R)),0.,R<60 ? 1. : -1.,0.};
        auto Input=Costs;
        if (Variable)
        {
            Input.Scan+=N*73%120;
            Input.Add+=(N*131%450)-160;
            Input.Remove+=(N*31%240)-85;
            if (N%157==9) Input.Add=1850.;
            if (N%181==60) Input.Remove=1690.;
        }
        const auto T=Scene.Update(Eye,Range,Input,Paced);
        if (Coverage)
            for (const auto& [X,Y] : Scene.Live)
                std::printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
                    int(Range),StepCm,int(Costs.Scan),int(Costs.Add),int(Costs.Remove),
                    int(Variable),int(Paced),N,int(Eye.X),int(Eye.DX),X,Y);
        Adds+=T.Work.Added;
        Removes+=T.Work.Retired;
        Over+=T.Time>TimeUs;
        Worst=std::max(Worst,T.Time);
        PeakLive=std::max(PeakLive,int(Scene.Live.size()));
        PeakLeaving=std::max(PeakLeaving,T.Leaving);
        PeakRemove=std::max(PeakRemove,T.Work.Retired);
        WaitTicks+=T.Waiting>0;
        // Count missing keys near the player even on settled early returns.
        int Missing=0;
        for (int Y=-6;Y<=6;++Y)
        for (int X=-6;X<=10;++X)
        {
            const double DX=(X+.5)*1200.-Eye.X,DY=(Y+.5)*1200.-Eye.Y;
            if (Scene.Live.contains({X,Y})) continue;
            if (DX*DX+DY*DY<=2750.*2750.) ++Miss;
            else if (DX*DX+DY*DY<=Range*Range && DX*Eye.DX>=0.) ++Missing;
        }
        PeakFarMiss=std::max(PeakFarMiss,Missing);
        FarMiss+=Missing;
    }
    if (!Coverage) std::printf("range=%.0f step=%d %s %s cost=%.0f/%.0f/%.0f added=%d removed=%d max_remove=%d "
                "max_live=%d peak_deferred=%d queued_add_ticks=%d missing_near=%d missing_far=%d "
                "peak_far=%d over=%d max_us=%.0f\n",
                Range,StepCm,Paced?"paced":"stock",Variable?"varied":"fixed",Costs.Scan,Costs.Add,Costs.Remove,
                Adds,Removes,PeakRemove,PeakLive,PeakLeaving,WaitTicks,Miss,FarMiss,PeakFarMiss,Over,Worst);
}

void Boundaries()
{
    int Runs=0;
    auto NoWork=[&](int){++Runs;};
    for (double T : {-1.,1500.,1800.,std::numeric_limits<double>::quiet_NaN()})
        Advance(60,12,12,[&]{return T;},NoWork,NoWork);
    assert(Runs==0);
    double Clock=1.;
    const auto W=Advance(MaxResident,60,120,[&]{return Clock;},NoWork,[&](int){Clock+=1800.;});
    assert(W.Added==0 && W.Retired==1 && W.MaxRetireUs==1800. && Runs==0);
    Clock=50.;
    const auto Burst=Advance(60,6,8,[&]{return Clock;},[&](int I){Clock+=I ? 1900. : 125.;},
                             [&](int){Clock+=300.;});
    assert(Burst.Added==2 && Burst.Retired==0 && Burst.MaxAddUs==1900. && Clock==2075.);
    for (double Range : {2000.,4800.,6200.})
    {
        FMeadow A,B;
        for (auto Eye : {FPose{0.,0.,1.,0.},FPose{0.,0.,-1.,0.},FPose{40000.,-9000.,.6,.8},
                         FPose{-13900.,4050.,0.,0.},FPose{-.25,-.5,-.8,.6}})
        {
            A.Settle(Eye,Range,false);
            B.Settle(Eye,Range,true);
            assert(A.Live==B.Live && !A.Live.empty());
        }
        // Repeated jumps with one slow addition never exceed the resident cap.
        for (int I=0;I<450;++I)
            B.Update({I%2 ? 42000. : -42000.,100.*I,1.,0.},Range,{30.,1790.,201.},true);
        assert(B.Live.size()<=MaxResident);
        B.Settle({0.,0.,1.,0.},Range,true);
        FMeadow Fresh;
        Fresh.Settle({0.,0.,1.,0.},Range,false);
        assert(B.Live==Fresh.Live);
    }
}
}

int main(int argc, char** argv)
{
    const bool Coverage=argc==2 && std::string_view(argv[1])=="--coverage";
    if (!Coverage && argc!=1) return 2;
    if (Coverage) std::puts("range\tstep\tscan\tadd\tretire\tvariable\tpaced\ttick\tcenter_x_cm\tlook_dx\ttile_x\ttile_y");
    Boundaries();
    for (double Range : {2000.,4800.,6200.})
    for (FCosts Costs : {FCosts{50.,200.,60.},FCosts{50.,300.,120.},FCosts{50.,700.,300.}})
    for (bool Trial : {false,true}) Route(Range,Costs,Trial,Coverage);
    for (double Range : {4800.,6200.})
    for (bool Trial : {false,true}) Route(Range,{50.,300.,120.},Trial,Coverage,76,true);
    if (!Coverage) std::puts("PASS budget, fixed-view convergence, cancellation by re-evaluation, caps and saturation");
    return std::fflush(stdout) || std::ferror(stdout) ? 1 : 0;
}

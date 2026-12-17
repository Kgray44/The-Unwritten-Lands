// Standalone math only. Optional stdin is produced by CutReplay.py.
// One unchanged fixed lens. Preserve the recorded normal burst sizes as
// opportunity slots, never as a prediction of a future GT time budget.
#include "../../../Source/UnwrittenLands/Performance/Perception/CutWindow.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <iostream>

using Unwritten::Perception::FCutWindow;
static void Check(bool Ok,int Line)
{
    if (!Ok) { std::fprintf(stderr,"FAIL line %d\n",Line); std::exit(1); }
}
#define EXPECT(Test) Check(bool(Test),__LINE__)

static void Cases()
{
    FCutWindow Gate;
    unsigned Calls=0;
    EXPECT(!Gate.Room(1,1.));
    EXPECT(!Gate.Room(2,1.016));
    EXPECT(Gate.Room(3,1.031));
    EXPECT(!Gate.Room(5,1.032));
    EXPECT(!Gate.Room(6,std::numeric_limits<double>::quiet_NaN()));
    EXPECT(!Gate.Room(7,1.04));
    Gate.Plan(1,1.,true,false,5,1,0,0);
    EXPECT(!Gate.Try(4,1.05,true,5,false,[&](int,int){ ++Calls; return 0.; }) && !Calls);
    Gate.Cancel();
    auto Add=[&](int X,int Y) { EXPECT(X==-3 && Y==-5); ++Calls; return 700.; };
    Gate.Plan(1,4.,false,true,5,48,-3,-5);
    EXPECT(!Gate.Pending()); // Never on initial spawn or an ordinary walk.
    Gate.Plan(2,4.1,true,false,5,48,-3,-5);
    EXPECT(!Gate.Try(2,4.1,true,5,true,Add));
    EXPECT(!Gate.Try(4,4.14,true,5,true,Add));
    EXPECT(Gate.Try(5,4.15,true,5,true,Add) && Calls==1);
    EXPECT(!Gate.Try(6,4.16,true,6,true,Add));
    Gate.Plan(8,4.2,false,true,8,45,-3,-5);
    EXPECT(Gate.Pending());
    EXPECT(!Gate.Try(9,4.26,false,8,true,Add)); // new camera
    Gate.Plan(14,4.3,false,true,10,43,-3,-5);
    EXPECT(!Gate.Pending() && Calls==1);
    for (int Error=0;Error<9;++Error)
    {
        Gate.Plan(100,6.,true,false,5,48,-3,-5);
        EXPECT(Gate.Pending());
        const double Invalid=std::numeric_limits<double>::quiet_NaN();
        if (Error==0) Gate.Cancel(); // ClearGenerated
        if (Error==1) EXPECT(!Gate.Try(101,6.11,true,5,true,Add));
        if (Error==2) EXPECT(!Gate.Try(101,6.06,true,6,true,Add));
        if (Error==3) EXPECT(!Gate.Try(99,6.06,true,5,true,Add));
        if (Error==4) EXPECT(!Gate.Try(101,Invalid,true,5,true,Add));
        if (Error==5) EXPECT(Gate.Try(101,6.06,true,5,true,[](int,int){ return 1501.; }));
        if (Error==6) EXPECT(!Gate.Try(101,6.06,true,5,true,[](int,int){ return -1.; }));
        if (Error==7) Gate.Plan(101,6.1,false,true,176,1,1,1);
        if (Error==8) Gate.Plan(101,6.1,false,true,174,3,1,1);
        Gate.Plan(110,6.2,false,true,10,43,-3,-5);
        EXPECT(!Gate.Pending() && Calls==1);
    }
}

static void Replay()
{
    struct FItem { int Tick, X, Y, Plants; double Fit; };
    FItem Items[48]{};
    for (int I=0;I<48;++I)
    {
        auto& E=Items[I];
        EXPECT(std::cin>>E.Tick>>E.X>>E.Y>>E.Plants>>E.Fit);
        EXPECT(E.Tick>=2 && E.Tick<=300 && (E.Tick-2)%6==0 && E.Plants>0 &&
               E.Plants<=1440 && std::isfinite(E.Fit) && (E.Fit==-1. || E.Fit>0.));
        EXPECT(!I || E.Tick>=Items[I-1].Tick);
        for (int J=0;J<I;++J) EXPECT(Items[J].X!=E.X || Items[J].Y!=E.Y);
    }
    for (int Scenario=0;Scenario<4;++Scenario)
    {
        FCutWindow Gate;
        int Next=0,Last=0,Extras=0,Plants=0;
        for (int F=2;Next<48 && F<=300;++F)
        {
            auto Use=[&]() { Plants+=Items[Next++].Plants; Last=F; };
            if ((F-2)%6==0)
            {
                int Slots=0;
                for (const auto& E:Items) if (E.Tick==F) ++Slots;
                EXPECT(Slots>0 && Slots<=4);
                while (Slots-- && Next<48) Use();
                if (Next==48) break;
                Gate.Plan(F,28.+F/60.,F==2,true,Next,48-Next,Items[Next].X,Items[Next].Y);
            }
            if (!Scenario || !Gate.Pending()) continue;
            Gate.Try(F,28.+F/60.,true,Next,true,[&](int X,int Y)
            {
                const auto& E=Items[Next];
                EXPECT(X==E.X && Y==E.Y);
                ++Extras;
                Use();
                // Sensitivity only. Setup, registration, submission and
                // unclocked placements are not available in the source run.
                if (Scenario==1) return 0.;
                if (Scenario==2) return E.Fit<0. ? 1501. : E.Fit+500.;
                return 1501.;
            });
        }
        EXPECT(Next==48 && Plants==4295 && Last<=Items[47].Tick);
        EXPECT(Scenario || Last==Items[47].Tick);
        std::printf("%d %d %d %d\n",Scenario,Last,Extras,Plants);
    }
}

int main(int Argc,char**)
{
    Cases();
    if (Argc>1) Replay();
    else std::printf("PASS cut window bytes=%zu\n",sizeof(FCutWindow));
}

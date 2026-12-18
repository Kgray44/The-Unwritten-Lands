// Portable GT clock and frame association tests. No engine code.
#include "../../../Source/UnwrittenLands/Performance/Perception/StageJournal.h"
#include <cstdlib>
#include <cstdio>
#include <memory>

using namespace Unwritten::Perception;

static void Check(bool Pass,int Line)
{
    if (!Pass) { std::fprintf(stderr,"FAIL line %d\n",Line); std::exit(1); }
}
#define EXPECT(Test) Check(bool(Test),__LINE__)

static void Add(FTileClock& C,std::uint64_t Frame,double T,unsigned N)
{
    C.Generating(T);
    EXPECT(C.GeneratingAt(Frame) && !C.GeneratingAt(Frame+1));
    C.Placed(T+.002,N);
    if (N)
    {
        C.Registering(T+.003);
        C.Registered(T+.0031);
        C.Submitted(T+.0034);
    }
}

static void Sparse()
{
    // 60 Hz main view, 10 Hz island. Start between island ticks.
    auto J=std::make_unique<FStageJournal>();
    FTileClock C;
    C.Begin(96,0.); C.End(.01);
    for (unsigned I=0;I<24;++I)
    {
        if (I%6==2)
        {
            C.Begin(100+I,I);
            if (I==8) C.Scan();
            C.End(I+.001);
        }
        EXPECT(J->Push(C,100+I,{}));
    }
    const auto R=J->Collect(100,24,{});
    EXPECT(R && R->Sum.Updates==2 && R->Sum.Scans==1);
    EXPECT(std::abs(R->Sum.Update-2000.)<1.e-6 && std::abs(R->Peak-1000.)<1.e-6);
    for (unsigned Failure=0;Failure<6;++Failure)
    {
        J=std::make_unique<FStageJournal>();
        FTileClock Clock;
        EXPECT(J->Push(Clock,10,{}));
        if (Failure==0) // No actor updates over the entire capture is unavailable.
        {
            for (unsigned I=1;I<16;++I) EXPECT(J->Push(Clock,10+I,{}));
            EXPECT(!J->Collect(10,16,{}));
            continue;
        }
        FTurnover T{};
        if (Failure==1) { T.Added=1; T.Keys=1; T.Bare=1; }
        if (Failure==2) { Clock.Begin(12,1.); Clock.End(2.); }
        if (Failure==3) { Clock.Begin(10,1.); Clock.End(2.); }
        if (Failure==4) Clock.Begin(11,1.);
        if (Failure==5)
        {
            Clock.Begin(10,1.); Clock.End(2.);
            Clock.Begin(11,3.); Clock.End(4.);
        }
        EXPECT(!J->Push(Clock,11,T));
    }
}

int main()
{
    Sparse();
    FTileClock C;
    FKeyTotals Keys;
    auto J=std::make_unique<FStageJournal>();
    // First five and last five include real operations to catch trim mistakes.
    for (unsigned I=0;I<14;++I)
    {
        const auto F=100+I;
        C.Begin(F,I);
        FTurnover D{};
        D.Keys=4;
        D.Bare=2;
        if (I!=6 && I!=8)
        {
            C.Scan();
            C.Removing(I+.001); C.Removed(I+.002,true);
            C.Removing(I+.003); C.Removed(I+.0035,false);
            Add(C,F,I+.004,0);
            Add(C,F,I+.008,I+1);
            D.Added=2;
            D.Removed=2;
            D.NewPlants=I+1;
        }
        else if (I==6) C.Scan();
        EXPECT(!C.Read(F));
        C.End(I+.015);
        EXPECT(!C.Read(F+1));
        EXPECT(J->Push(C,F,D));
    }
    Keys.Sum.Added=Keys.Sum.Removed=4;
    Keys.Sum.NewPlants=14;
    const auto R=J->Collect(100,14,Keys);
    EXPECT(R && R->Sum.Scans==3 && R->Sum.Batches==2 && R->Sum.Destroyed==2);
    EXPECT(std::abs(R->Peak-15000.)<1.e-6 && std::abs(R->Sum.Update-60000.)<1.e-6);
    EXPECT(std::abs(R->Sum.Placement-8000.)<1.e-6 && std::abs(R->Sum.Setup-2000.)<1.e-6);
    EXPECT(std::abs(R->Sum.Registration-200.)<1.e-6 && std::abs(R->Sum.Submission-600.)<1.e-6);
    EXPECT(std::abs(R->Sum.Retirement-3000.)<1.e-6);
    EXPECT(!J->Collect(95,14,Keys) && !J->Collect(100,19,Keys) && !J->Collect(100,10,Keys));
    ++Keys.Sum.NewPlants;
    EXPECT(!J->Collect(100,14,Keys));
    --Keys.Sum.NewPlants;
    EXPECT(!J->Push(C,114,{}) && !J->Collect(100,14,Keys));

    C.Begin(114,20.); C.Begin(114,20.); C.End(21.); EXPECT(!C.Read(114));
    C.Begin(115,20.); C.End(19.); EXPECT(!C.Read(115));
    C.Begin(116,20.); C.Scan(); C.Generating(21.); C.End(22.); EXPECT(!C.Read(116));
    C.Begin(117,20.); C.Scan(); C.Generating(21.); C.Placed(22.,2);
    C.Registering(23.); C.Submitted(24.); C.End(25.); EXPECT(!C.Read(117));
    C.Begin(118,0.); C.Scan(); C.Removing(1.); C.Removed(2.,true);
    C.End(std::numeric_limits<double>::quiet_NaN()); EXPECT(!C.Read(118));
    C.Begin(119,0.); C.Scan();
    for (int I=0;I<5;++I) { C.Generating(I); C.Placed(I,0); }
    C.End(5.); EXPECT(!C.Read(119));
    C.Begin(120,0.); C.Scan(); C.Generating(1.); C.Placed(2.,1441); C.End(3.);
    EXPECT(!C.Read(120));
    for (int Error=0;Error<6;++Error)
    {
        J=std::make_unique<FStageJournal>();
        FTileClock Clock;
        Clock.Begin(1,0.); Clock.End(0.); EXPECT(J->Push(Clock,1,{}));
        const unsigned F=Error==0 ? 3 : 2;
        Clock.Begin(F,1.); Clock.Scan(); Add(Clock,F,1.,1); Clock.End(2.);
        FTurnover D{};
        D.Keys=1; D.Added=1; D.NewPlants=1;
        if (Error==1) D.Bare=1;
        if (Error==2) D.Resized=1;
        if (Error==3) D.NewPlants=2;
        if (Error==4) D.Removed=1;
        if (Error==5) D.Added=0;
        EXPECT(!J->Push(Clock,F,D));
    }
    std::printf("PASS stage clocks, trim, ordering and independent counts. clock=%zu journal=%zu bytes\n",
                sizeof(FTileClock),sizeof(FStageJournal));
}

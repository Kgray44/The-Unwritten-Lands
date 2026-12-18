// Independent of the renderer. Build with assertions enabled.
#include "../../../Source/UnwrittenLands/Performance/Perception/TurnWork.h"
#include <cassert>
#include <iostream>
#include <limits>

using Unwritten::Perception::FTurnWork;

static void Add(FTurnWork& Work, int X, unsigned Count, unsigned Capacity, double At)
{
    Work.Generating(At);
    Work.Placed(At+.0002,X,2,Count,Capacity,Capacity*96u,96);
    if (Count)
    {
        Work.Clock.Registering(At+.0003);
        Work.Clock.Registered(At+.0006);
        Work.Submitted(At+.0008,Count,Count*128u,128);
    }
}

int main()
{
    FTurnWork Empty;
    Empty.Begin(1,10.);
    const auto* E=Empty.Finish(10.000001);
    assert(E && E->Updates==1 && !E->Scans && !E->Generated);
    assert(!Empty.Finish(11.));

    FTurnWork Full;
    Full.Begin(7,20.);
    Full.Clock.Scan();
    for (int I=0;I<176;++I)
    {
        Full.Removing(I%20-10,I/20-10,20.+I*.0001);
        Full.Clock.Removed(20.+I*.0001+.00004,I%2==0);
    }
    Add(Full,0,0,144,20.02);
    Add(Full,1,144,144,20.03);
    Add(Full,2,153,220,20.04);
    Add(Full,3,1440,1900,20.05);
    auto* S=Full.Finish(20.06);
    assert(S && S->Removed==176 && S->Destroyed==88 && S->Batches==3 && S->Plants==1737);
    assert(Full.Additions[0].Bytes==13824 && Full.Additions[2].Bytes==21120);
    assert(std::abs(S->Placement-800.)<.001 && std::abs(S->Retirement-7040.)<.001);
    assert(std::abs(S->Registration-900.)<.001 && std::abs(S->Submission-600.)<.001);
    assert(FTurnWork::Key(-50,-50)==1 && FTurnWork::Key(0,0)==5101 && FTurnWork::Key(50,50)==10201);
    assert(!FTurnWork::Key(std::numeric_limits<int>::min(),5));
    for (int Fault=0;Fault<8;++Fault)
    {
        FTurnWork W;
        W.Begin(8,100.);
        W.Clock.Scan();
        if (Fault==0) for (int I=0;I<5;++I) Add(W,I,1,144,100.+I*.001);
        if (Fault==1) Add(W,0,153,144,100.);
        if (Fault==2) Add(W,0,1441,2000,100.);
        if (Fault==3) Add(W,51,0,144,100.);
        if (Fault==4) W.Generating(100.);
        if (Fault==5)
        {
            W.Generating(100.);
            W.Placed(100.1,0,0,0,144,144,96);
        }
        if (Fault==6) W.Begin(9,100.1);
        if (Fault==7) for (int I=0;I<177;++I)
        {
            W.Removing(I%20,I/20,100.);
            W.Clock.Removed(100.,true);
        }
        assert(!W.Finish(101.));
    }
    std::cout << "turn work bytes=" << sizeof(FTurnWork) << " errors rejected=8\n";
}

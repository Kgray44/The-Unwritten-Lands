#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cassert>
#include <cstdio>

using namespace Ingenuity;

static Payload Snapshot(const Machine& M)
{
    Payload Data{};
    assert(Encode(M,{1,2,1,2},{2,1,2,1},Data));
    return Data;
}

int main()
{
    // Same simulated hour, sampled once, twice, and never viewed. A clock
    // tick is always owned by the machine, not by a presentation reader.
    Machine Visible, Unseen, Pair;
    double MaxJ=0., MaxMass=0.;
    int Rejected=0, Applied=0;
    unsigned Sequence=42;
    auto Press=[&](Action Control)
    {
        const auto Before=Snapshot(Visible);
        const bool Accepted=Visible.Command(Control);
        assert(Unseen.Command(Control)==Accepted && Pair.Command(Control)==Accepted);
        if (!Accepted)
        {
            ++Rejected;
            assert(Before==Snapshot(Visible));
        }
        else ++Applied;
    };
    for (int I=0; I<4; ++I) Press(Action::Snap);
    Press(Action::WindClutch);
    Press(Action::Select);
    for (int Sec=0;Sec<3600;++Sec)
    {
        Sequence=1664525u*Sequence+1013904223u;
        if (Sec%15==0)
        {
            Press(Action::Brake);
            for (int N=0; N<4; ++N) Press(Action::Snap);
            Press(Action::WindClutch);
            for (unsigned N=0; N<(Sequence>>28)%5; ++N) Press(Action::Select);
            for (unsigned N=0; N<(Sequence>>16)%5; ++N) Press(Action::Open);
        }
        else Press(static_cast<Action>((Sequence>>24)%8));
        const double Wind=(Sequence>>16)%27;
        // 120 Hz render, 30 Hz render, and an entire second deferred.
        for (int I=0; I<120; ++I) assert(Visible.Advance(1./120.,Wind));
        for (int I=0; I<30; ++I) assert(Pair.Advance(1./30.,Wind));
        assert(Unseen.Advance(1.,Wind));
        while (Unseen.Debt>=Machine::Step) assert(Unseen.Advance(0.,Wind));
        MaxJ=std::max(MaxJ,std::abs(Visible.ResidualJ()));
        MaxMass=std::max(MaxMass,1000.*std::abs(Visible.Tanks.LowerM3+Visible.Tanks.UpperM3-1.));
        assert(Visible.Debt<1.e-12 && Unseen.Debt<1.e-12 && Pair.Debt<1.e-12);
        // Ignore only a sub-picosecond difference in accumulator rounding.
        Visible.Debt=Pair.Debt=Unseen.Debt=0.;
        const auto Single=Snapshot(Visible), Read1=Snapshot(Pair), Read2=Snapshot(Pair);
        assert(Single==Read1 && Read1==Read2 && Snapshot(Unseen)==Single);
        if (Sec%60==0)
        {
            Machine Restart;
            assert(Decode(Single,{1,2,1,2},{2,1,2,1},Restart));
            Unseen=Restart;
        }
    }
    assert(MaxJ<1.e-5 && MaxMass<1.e-8 && Visible.LightJ>0. && Visible.Tool.WorkJ()>0.);
    std::printf("3600 s pass, commands accepted %d rejected %d, peak %.4g J, %.4g kg\n",
        Applied,Rejected,MaxJ,MaxMass);
}

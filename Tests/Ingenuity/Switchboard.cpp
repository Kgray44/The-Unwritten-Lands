#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cassert>
#include <cstdio>

using namespace Ingenuity;

int main()
{
    Machine M;
    Switchboard Board;
    assert(!M.Connect(Board));
    for (int I=0;I<4;++I) assert(M.Command(Action::Snap));
    for (int I=0;I<4;++I) assert(M.Command(Action::Open));
    assert(!Board.Pick(7) && !Board.Pick(-1));
    assert(Board.Pick(3) && Board.Pick(1) && Board.Pick(4) && Board.Pick(2));
    assert(Board.Resolve()==Wiring::Single && M.Connect(Board));
    assert(!Board.Pick(4) && !Board.Pick(3));
    for (int I=0;I<180;++I) assert(M.Advance(M.Step));
    const auto StillTurning=M.Speed, Stored=M.Cell.StoredJ;
    Board.Undo();
    assert(StillTurning>0. && !Board.Resolve() && !M.Connect(Board));
    assert(M.Circuit==Wiring::Single && M.Cell.StoredJ==Stored && M.Speed==StillTurning);
    assert(Board.Pick(4) && !Board.Pick(1) && Board.Focus()==4 && Board.Pick(5));
    assert(Board.Pick(6) && Board.Pick(2) && Board.Resolve()==Wiring::Series);
    assert(M.Connect(Board) && M.Speed==StillTurning && M.Cell.StoredJ==Stored);
    assert(M.Advance(M.Step) && M.Meter.Board.B.LampJ>0.);
    for (int Kind=0;Kind<5;++Kind)
    {
        const auto C=Wiring(Kind);
        const auto Ref=Switchboard::From(C);
        assert(Ref.Resolve()==C && M.Connect(Ref));
        Payload Bytes;
        Machine Next;
        assert(Encode(M,{1},{2},Bytes) && Decode(Bytes,{1},{2},Next));
        assert(Switchboard::From(Next.Circuit).Resolve()==C);
        for (int I=0;I<30;++I) assert(M.Advance(M.Step) && M.Valid());
        assert(M.Meter.Electric.Tripped==(C==Wiring::Fault));
    }
    int Accepted=0,Incomplete=0;
    // Full 2^6 search over the keyed cable set. No ambiguous branch
    // or dangling terminal can replace the last working installation.
    for (int Pattern=0;Pattern<64;++Pattern)
    {
        const Switchboard::Lead Edges[]={{1,2},{1,3},{1,5},{2,4},{2,6},{4,5}};
        Switchboard Trial;
        bool Filled=true;
        for (int I=0;I<6;++I)
            if (Pattern&(1<<I))
                if (!Trial.Pick(Edges[I].From) || !Trial.Pick(Edges[I].To)) { Filled=false; break; }
        if (!Filled) continue;
        if (Trial.Resolve())
        {
            const auto Canonical=Switchboard::From(*Trial.Resolve());
            assert(Trial.Cables().size()==Canonical.Cables().size());
            for (auto Link:Trial.Cables()) assert(Canonical.Has(Link.From,Link.To));
            ++Accepted;
        }
        else { assert(!M.Connect(Trial)); ++Incomplete; }
    }
    assert(Accepted==5 && Incomplete>0);
    std::printf("PASS 64 lead sets, %d complete, %d incomplete, others incompatible. Rewiring retained %.6f rad/s and %.6f J.\n",
                Accepted,Incomplete,StillTurning,Stored);
}

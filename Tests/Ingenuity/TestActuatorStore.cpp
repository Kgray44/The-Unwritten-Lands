#include "StoreReview.h"
#include <cassert>

using namespace Ingenuity;
int main()
{
    // Keep the original fixed-position fixture and its accepted-work trace.
    assert(ReviewExchange());
    const FGuid World(12,1,1,1),High(22,1,1,1),Low(33,1,1,1);
    FStoreDrive::Store A{World,High,0,900000000,1000000000,1.5,1.};
    FStoreDrive::Store B{World,Low,0,100000000,1000000000,0.,1.};
    Machine M;
    M.Motion.Enabled=true;
    for (int N=0;N<3;++N) assert(M.Command(Action::Snap));
    for (int N=0;N<4;++N) assert(M.Command(Action::Open));
    FStoreDrive Link(World,{4,4,4,4},{5,5,5,5},A,B,M);
    assert(M.Aperture()==0.);
    for (int I=0;I<90;++I)
    {
        const auto Seen=Link.Current();
        const auto Prior=A.VolumeUL;
        const auto PriorJ=M.LostJ;
        assert(Link.Advance(Seen));
        const auto Gate=M.Motion.Gate;
        if (I==0) assert(Gate.At>0. && Gate.At<.1 && Prior>A.VolumeUL && Prior-A.VolumeUL<50000);
        assert(M.Valid() && M.LostJ>=PriorJ && M.Meter.ShaftW*M.Step<=M.Meter.Water.ShaftJ+1.e-9);
        const auto Spent=M.LostJ;
        const auto Revision=A.Revision;
        assert(!Link.Advance(Seen));
        assert(Gate.At==M.Aperture() && Gate.Rate==M.Motion.Gate.Rate &&
            A.Revision==Revision && A.VolumeUL+B.VolumeUL==1000000000 && M.LostJ==Spent);
    }
    assert(M.Aperture()==1.);
    assert(M.Command(Action::Close));
    // A refusal inside staging after a valid ticket cannot move the gate.
    const auto Capacity=B.CapacityUL; B.CapacityUL=0;
    assert(!Link.Advance(Link.Current()) && M.Aperture()==1. && M.Motion.Gate.Rate==0.);
    B.CapacityUL=Capacity;
    assert(Link.Advance(Link.Current()) && M.Aperture()<1.);
    std::printf("PASS moving linkage, transaction rollback and spent receipts, residual %.12g J\n",M.ResidualJ());
}

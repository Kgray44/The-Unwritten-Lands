// Optional, compile with the Optimization Campaign Source/UnwrittenLands on /I.
#include "../../Source/UnwrittenLands/Engineering/Relevance.h"
#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cassert>
#include <cstdio>

#if __has_include("Performance/Perception/Expansion.h")
int main()
{
    using namespace Unwritten::Perception;
    namespace Lens=Unwritten::Perception::Expansion;
    using namespace Ingenuity;
    FView Views[2]{};
    FProjection::FMatrix Matrix{};
    Matrix[0][0]=-1.; Matrix[1][1]=1.; Matrix[2][3]=-1.; Matrix[3][2]=.1;
    for (auto& V:Views) { V.Projection=FProjection::From(Matrix); assert(V.Projection.Valid); }
    Views[1].Eye.X=1.;
    const FBounds Box{{0.,0.,40.},{1.3,2.5,1.4},0.};
    const Lens::FRevision Key{1,0,1,2};
    Payload Reference;
    for (int Readers=0;Readers<=2;++Readers)
    {
        FInputs Inputs{};
        Inputs.Views={Views,size_t(Readers)};
        Inputs.InterestedConnections=Readers;
        Machine M;
        for (int N=0;N<4;++N) assert(M.Command(Action::Snap));
        const auto Idle=Subject(M,Key,Box,false,false,true);
        assert(!Lens::Resolve(Idle,Inputs).ServerAwake);
        assert(Lens::Resolve(Subject(M,Key,Box,true,false,true),Inputs).ServerAwake);
        assert(Lens::Resolve(Subject(M,{},Box,false,false,true),Inputs).ServerAwake);
        for (int N=0;N<4;++N) assert(M.Command(Action::Open));
        for (int Step=0;Step<420;++Step)
        {
            if (Step==110) assert(M.Command(Action::Select));
            if (Step==300)
            {
                for (int N=0;N<4;++N) assert(M.Command(Action::Close));
                assert(M.Command(Action::Select));
            }
            const auto S=Subject(M,Key,Box,false,false,false);
            const auto Decision=Lens::Resolve(S,Inputs);
            assert(!Decision.Demand.DirectViews && Decision.ServerAwake);
            assert(Decision.ContinuityRequired && Decision.SavePinned);
            assert(Decision.Demand.Required & Bit(EChannel::Authority));
            if (Readers) assert(Decision.Demand.Required & Bit(EChannel::Replication));
            assert(M.Advance(M.Step));
        }
        Payload State;
        assert(Encode(M,{1,0,0,1},{0,2,0,0},State));
        if (Readers) assert(State==Reference);
        else Reference=State;
        assert(M.Height>0. && M.LightJ>0.);
        std::printf("%d offscreen views, rise %.5f m, lamp %.4f J, stored %.4f J\n",
            Readers,M.Height,M.LightJ,M.Cell.StoredJ);
    }
    Matrix[0][0]=1.; Matrix[2][3]=1.;
    Views[0].Projection=FProjection::From(Matrix);
    FInputs Visible{};
    Visible.Views={Views,2};
    assert(Lens::Resolve(Subject({},Key,Box,false,false,true),Visible).Demand.DirectViews==1);
}
#else
int main() { std::puts("NOT RUN: add the optional Living Lens provider to the include path"); return 77; }
#endif

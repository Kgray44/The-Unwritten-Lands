#include "../../Source/UnwrittenLands/Landscape/SpruceChanges.h"
#include <cassert>
namespace S=Living::SpruceFrame;
namespace F=S::F;
namespace M=S::M;
namespace I=S::I;

int main()
{
    using C=S::Change;
    constexpr S::Key ticket{204,1,2,3,4,5};
    static_assert(C::Bit(-4,0,-1,0)==1 && C::Bit(-1,0,-1,0)==8);
    static_assert(C::Bit(-1,-1,-1,-1)==32768 && C::Bit(0,0,-1,0)==0);
    std::array<F::Row,2> rows{};
    std::array<I::Record,2> plans{};
    for (int i=0;i<2;++i)
    {
        auto& r=rows[i];
        r.Tree={F::Id(ticket.Seed,i ? -1 : -20,0),101,i ? -1. : -63.,1.,0.,1.,0.};
        r.RootM=M::Plan::RootM;
        r.CrownM=M::Plan::CrownM;
        r.HeightM=M::Plan::HeightM;
        r.Solid=true; r.Mount=F::Seat::Canopy101;
        plans[i]=M::Resolve({r.Tree.Id,101,1.,0.,0.,0.,0.,.25,.75,.5});
    }
    const I::Batch b{ticket,-1,0,rows,plans};
    std::array eyes{S::View{-63.,1.,1.58,720.}};
    S::Snapshot active,next,altered;
    assert(active.Capture(ticket,b,eyes,S::Quality::Full));
    assert(C::Mask(active,active,false)==0 && C::Mask(active,active,true)==9);
    eyes[0].X=-1.;
    assert(next.Capture(ticket,b,eyes,S::Quality::Full,&active));
    assert(C::Mask(active,next,false)==9);
    assert(!C::Adopt(active,next,-2,0));
    assert(C::Adopt(active,next,-1,0));
    assert(C::Mask(active,next,false)==1);
    assert(C::Adopt(active,next,-4,0));
    assert(C::Mask(active,next,false)==0);
    rows[0].Tree.Z=.001;
    assert(altered.Capture(ticket,b,eyes,S::Quality::Full));
    assert(!C::Mask(active,altered,false));
    assert(!C::Adopt(active,altered,-4,0));
}

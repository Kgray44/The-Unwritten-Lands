#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerInspection.h"
#include <cassert>
#include <limits>

int main()
{
    using namespace ExplorerInspection;
    for (const int Hz : {24,30,60,90,144,240})
    {
        Orbit Lens;
        const auto Start=Lens.Update(0,23,1.6,false,0.,false);
        assert(Start.Height==238. && Start.Yaw==-15.);
        Lens.Adjust(2,3.25,.12);
        auto Previous=Start;
        for (int I=0;I<Hz;++I)
        {
            const auto Next=Lens.Update(2,0,1.6,false,1./Hz,false);
            assert(Next.Yaw>=Previous.Yaw && Next.Yaw<=3.251);
            assert(Next.Height<=Previous.Height && Next.Height>=32.);
            assert(Next.Face>=Previous.Face && Next.Face<=1.);
            Previous=Next;
        }
        assert(std::abs(Previous.Yaw-3.25)<.0001 &&
            std::abs(Previous.Height-44.*std::exp2(-.12))<.01);
        const auto Side=Lens.Update(2,6,1.6,true,0.,true);
        assert(std::abs(Side.Yaw-93.25)<.00001 && Side.Brim==1. && Side.Height>=58.);
        const double Prior=Lens.Stops[2];
        Lens.Adjust(2,std::numeric_limits<double>::quiet_NaN(),1.);
        assert(Lens.Drag==3.25 && Lens.Stops[2]==Prior);
        Lens.Reset(2);
        const auto Face=Lens.Update(2,0,1.6,false,0.,true);
        assert(Face.Yaw==0. && Face.Height==44. && Face.Brim==0.);
        Lens.Adjust(2,.4,1000.);
        assert(std::abs(Lens.Update(2,0,1.6,false,0.,true).Height-32.)<.0001);
        Lens.Adjust(2,0.,-.02);
        assert(Lens.Update(2,0,1.6,false,0.,true).Height>32.);
        assert(Lens.Update(0,0,1.6,false,0.,true).Height==238.);
        Lens.Adjust(0,-.4,-1000.);
        assert(std::abs(Lens.Update(0,0,1.6,false,0.,true).Height-294.)<.0001);
        Lens.Adjust(0,0.,.02);
        assert(Lens.Update(0,0,1.6,false,0.,true).Height<294.);
        const auto Boots=Lens.Update(3,12,1.6,false,0.,true);
        assert(Boots.Height==94. && Boots.Boots==1.);
        assert(Lens.Update(4,0,1.6,false,1.,true).Height==Boots.Height);
        Lens.Adjust(3,0.,.7);
        assert(std::abs(Lens.Update(3,12,1.6,false,0.,true).Height-82.)<.0001);
        Lens.Adjust(2,0.,500.,true);
        const auto Tight=Lens.Update(2,1,1.6,true,0.,true);
        assert(Tight.Height>=61.87);
        Lens.Adjust(2,0.,-.02,true);
        assert(Lens.Update(2,1,1.6,true,0.,true).Height>Tight.Height);
    }
    return 0;
}
#endif

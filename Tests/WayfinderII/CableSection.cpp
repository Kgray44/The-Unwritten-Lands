#include "../../Source/UnwrittenLands/UI/WayfinderII/CableSection.h"
#include <cassert>
using namespace WayfinderII::Section;
int main()
{
    Draft D;
    const auto Original=D.Stock;
    assert(!D.Change({Edit::Remove}) && !D.Change({Edit::Tint,1}) && D.Stock==Original);
    assert(D.Change(D.RotateColour(-1)) && D.Stock.Cores[0].Color==Colour::Violet);
    for (int I=2;I<6;++I)
    {
        assert(D.Change({Edit::Add}) && D.Pick==I && D.Stock.Valid());
        assert(D.Change({Edit::Gauge,I%3}));
        assert(D.Stock.Cores[I].Gauge==Grade(I%3));
    }
    assert(!D.Change({Edit::Add}) && !D.Change({Edit::Select,-1}) && !D.Change({Edit::Select,6}));
    assert(D.Change({Edit::Next}) && D.Pick==0 && D.Change({Edit::Previous}) && D.Pick==5);
    const auto Full=D.Stock;
    for (int I=0;I<6;++I)
    {
        assert(D.Change({Edit::Select,I}));
        for (int J=0;J<3;++J)
        {
            assert(D.Change({Edit::Gauge,J}));
            for (int K=0;K<6;++K) if (K!=I) assert(D.Stock.Cores[K]==Full.Cores[K]);
        }
        assert(D.Change({Edit::Gauge,int(Full.Cores[I].Gauge)}));
        for (int J=0;J<8;++J) assert(D.Change(D.RotateColour(1)) && D.Stock.Valid());
        D.Stock=Full;
    }
    assert(D.Change({Edit::Select,1}) && D.Change({Edit::Remove}) && D.Stock.Cores[1]==Full.Cores[2]);
    assert(!D.Change({Edit::Gauge,3}) && !D.Change({Edit::Tint,8}));
    assert(Original==Recipe{});
    return 0;
}

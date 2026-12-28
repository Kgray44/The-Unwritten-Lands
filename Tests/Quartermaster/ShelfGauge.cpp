// Assert-enabled portable geometry controls. No game inventory.
#include "../../Source/UnwrittenLands/Quartermaster/ShelfGauge.h"
#include <cassert>
#include <limits>

int main()
{
    using Quartermaster::ShelfGauge::Ends;
    Ends Top(525.);
    assert(!Top.Enough(240,false) && Top.Clear(true)==1050);
    assert(Top.Add(-285,15) && Top.Enough(240,false) && !Top.Enough(241,false));
    assert(Top.BetterEnd() && Top.Clear(true)==510);
    assert(Top.Add(300,450) && !Top.BetterEnd() && Top.Clear(true)==75);
    auto Other=Ends(525.);
    assert(Other.Add(300,450) && Other.Add(-285,15));
    assert(Other.Clear(true)==Top.Clear(true) && Other.Clear(false)==Top.Clear(false));
    assert(!Other.Add(500,526) && !Other.Enough(1,false) && !Other.Add(-1,1));
    auto Near=Ends(617.5);
    assert(Near.Add(-377.501,0) && Near.Clear(false)==239 && !Near.Enough(240,false));
    assert(!Near.Enough(0,true) && !Near.Enough(UINT64_MAX,true));
    auto Tampered=Ends(525.);
    Tampered.First=std::numeric_limits<double>::quiet_NaN();
    assert(Tampered.Clear(false)==0 && !Tampered.Enough(1,false) && !Tampered.Add(-1,1));
    auto Over=Ends(525.);
    Over.Pieces=1; Over.First=-526.; Over.Last=0.;
    assert(!Over.Clear(false) && !Over.Enough(1,true));
    auto Empty=Ends(525.);
    Empty.First=0.;
    assert(!Empty.Clear(true) && !Empty.Add(-1,1));
    auto Broken=Ends(837.5);
    assert(!Broken.Add(0,std::numeric_limits<double>::quiet_NaN()) && !Broken.Clear(true));
    assert(!Ends(std::numeric_limits<double>::infinity()).Enough(1,false));
    assert(!Ends(0).Add(-1,1));
    for (auto Half:{525.,617.5,837.5})
        for (int Turn=0;Turn<24;++Turn)
        {
            const auto Radians=Turn*std::acos(-1.)/12.;
            const double Reach=160.*std::abs(std::cos(Radians))+140.*std::abs(std::sin(Radians));
            auto A=Ends(Half),B=Ends(Half);
            assert(A.Add(-Reach-35.,Reach-35.) && B.Add(-Reach+35.,Reach+35.));
            assert(A.Clear(false)==B.Clear(true) && B.Clear(false)==A.Clear(true));
            assert(A.Enough(240,false)==(Half-Reach-35.>=240.));
        }
}

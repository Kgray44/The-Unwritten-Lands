// Assert-enabled portable geometry controls. No game inventory.
#include "../../Source/UnwrittenLands/Quartermaster/ShelfGauge.h"
#include <cassert>
#include <limits>
#include <iostream>
#include <initializer_list>

int main()
{
    using Quartermaster::ShelfGauge::Ends;
    using Quartermaster::ShelfGauge::NearestCentre;
    double Mark=66.;
    assert(!NearestCentre(0,-20,19.999,20,Mark) && Mark==66.);
    assert(!NearestCentre(std::numeric_limits<double>::quiet_NaN(),-20,20,20,Mark) && Mark==66.);
    assert(!NearestCentre(0,20,-20,1,Mark) && !NearestCentre(0,-20,20,0,Mark));
    assert(NearestCentre(79.75,60,100,20,Mark) && Mark==80.);
    assert(NearestCentre(-79.75,-100,-60,20,Mark) && Mark==-80.);
    for (int Original=-20;Original<=20;++Original)
        for (int L=-15;L<15;++L)
            for (int R=L;R<=15;++R)
            {
                constexpr int Radius=3;
                const bool Ok=NearestCentre(Original,L,R,Radius,Mark);
                assert(Ok==(R-L>=2*Radius));
                if (!Ok) continue;
                assert(Mark-Radius>=L && Mark+Radius<=R);
                for (int X=L+Radius;X<=R-Radius;++X)
                    assert(std::abs(Mark-Original)<=std::abs(X-Original));
            }
    using Quartermaster::ShelfGauge::PaperPoint;
    using Quartermaster::ShelfGauge::PaperScale;
    using Quartermaster::ShelfGauge::CentreClear;
    for (double Width:{390.,780.,1200.})
        for (double Height:{180.,258.,516.})
            for (double Half:{525.,617.5})
                for (double Depth:{72.,166.})
                {
                    const double Scale=PaperScale(Width,Height,Half,Depth);
                    for (int X=-500;X<=500;++X)
                        assert(PaperPoint(Width/2+X*Scale,Height/2-15,Width,Height,Half,Depth,Mark) && Mark==X);
                    assert(!PaperPoint(Width/2,Height/2-16-Depth*Scale,Width,Height,Half,Depth,Mark));
                    assert(!PaperPoint(Width/2+1+Half*Scale,Height/2-15,Width,Height,Half,Depth,Mark));
                }
    assert(!PaperPoint(0.,0.,60.,108.,525.,95.,Mark));
    assert(!PaperPoint(0.,0.,780.,258.,-1.,95.,Mark));
    assert(CentreClear(31.,10.,-20.,20.) && CentreClear(-31.,10.,-20.,20.));
    assert(!CentreClear(30.999,10.,-20.,20.) && !CentreClear(80.,10.,20.,20.));
    assert(!CentreClear(std::numeric_limits<double>::infinity(),10.,-20.,20.));
    assert(!CentreClear(2001.,10.,-20.,20.));
    assert(!CentreClear(-2001.,10.,-20.,20.));
    using Quartermaster::ShelfGauge::EndCentre;
    for (const bool Far:{false,true})
    {
        assert(EndCentre(100.25,20.,160,Far,Mark) && Mark==(Far ? -79.75 : 79.75));
        const double Previous=Mark;
        assert(!EndCentre(100.25,20.,161,Far,Mark) && Mark==Previous);
        assert(!EndCentre(100.,20.,0,Far,Mark));
        assert(!EndCentre(100.,0.,1,Far,Mark));
        assert(!EndCentre(100.,std::numeric_limits<double>::quiet_NaN(),100,Far,Mark));
        for (int Half=1;Half<=18;++Half)
            for (int Radius=1;Radius<=Half;++Radius)
                for (int Need=1;Need<=2*Half;++Need)
                {
                    const bool Ok=EndCentre(Half,Radius,Need,Far,Mark);
                    assert(Ok==(Need+2*Radius<=2*Half));
                    if (!Ok) continue;
                    Ends Board(Half);
                    assert(Board.Add(Mark-Radius,Mark+Radius) && Board.Clear(Far)==unsigned(Need));
                }
    }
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
    std::cout<<"PASS 20295 nearest-centre intervals, 36036 paper aim roundtrips, 8436 end-mark checks, prior 72 rotated spans, malformed refusal\n";
}

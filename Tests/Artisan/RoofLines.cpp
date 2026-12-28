#include "Artisan/RoofLines.h"
#include <cassert>
#include <iostream>
#include <initializer_list>
#include <limits>
using namespace Artisan::RoofLines;
int main()
{
    const auto huge=std::numeric_limits<Unit>::max();
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    unsigned profiles=0, fits=0;
    for (unsigned i=0;i<8;++i) {
        const auto s=Slopes[i];
        for (Unit width=30;width<=2000;++width) {
            for (bool offset:{false,true}) {
                auto p=Outline(width,offset,i);
                assert(p.Valid() && p.Left+p.Right==p.Width*p.Denominator);
                assert(p.Ridge()>0 && p.Ridge()<width && p.Rise()>0);
                assert(offset ? p.Right==2*p.Left : p.Right==p.Left);
                assert(p.Height*s.Run==p.Right*s.Rise);
                for (bool first:{false,true}) {
                    Unit x=first?p.Left:p.Right, leg=p.Leg(first), d=x*x+p.Height*p.Height;
                    assert(leg>0 && leg*leg*p.Denominator*p.Denominator>=d);
                    assert((leg-1)*(leg-1)*p.Denominator*p.Denominator<d);
                }
                assert(!p.Clear(0) && !p.Clear(width) && !p.Clear(huge));
                ++profiles;
            }
        }
        for (Unit stock=1;stock<=4096;++stock) {
            const Unit n=LongestRun(stock,i), k=s.Rise*s.Rise+s.Run*s.Run;
            assert(n*n*k<=stock*stock*s.Run*s.Run);
            assert((n+1)*(n+1)*k>stock*stock*s.Run*s.Run);
            ++fits;
        }
        const Unit n=LongestRun(1000000,i);
        assert(n*n*(s.Rise*s.Rise+s.Run*s.Run)<=1000000000000ULL*s.Run*s.Run);
        auto r=Rafter(1100.,i);
        assert(r.Valid() && r.Length>=r.Along && r.Length>=r.Up);
        assert(Drag(i,0.)==i && Drag(i,nan)==i);
        assert(Drag(i,99999.)==7 && Drag(i,-99999.)==1);
    }
    const Profile invalid[]={{},{huge,huge,huge,huge,huge},{30,1,2,3,4},{2001,2001,2001,2001,2}};
    for (const auto p:invalid) assert(!p.Valid() && p.Ridge()==0 && p.Rise()==0 && p.Leg(true)==0 && p.Leg(false)==0 && !p.Clear(1));
    auto damaged=Outline(1000,true,0);++damaged.Height;assert(!damaged.Valid() && !damaged.Leg(false));
    assert(!Rafter(nan,0).Valid() && !Rafter(4.,0).Valid() && !Rafter(3701.,0).Valid() && !Rafter(50.,8).Valid());
    assert(!Outline(29,false,0).Valid() && !Outline(2001,false,0).Valid() && !Outline(30,false,8).Valid());
    assert(!LongestRun(1000001,0) && !LongestRun(1,8) && !LongestRun(0,0));
    assert((!Reach{1.,2.,std::numeric_limits<double>::infinity()}.Valid()));
    std::cout<<"PASS "<<profiles<<" gable/saltbox profiles; "<<fits<<" conservative stock fits; 8 pitches, malformed refusal, no ledger authority\n";
}

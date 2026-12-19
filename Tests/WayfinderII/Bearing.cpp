#include "../../Source/UnwrittenLands/UI/WayfinderII/Bearing.h"
#include <cassert>
#include <limits>
#include <initializer_list>

int main()
{
    using namespace WayfinderII;
    ConfirmPress Press;
    Press.Begin(0,false);
    Press.Observe(0,true);
    assert(!Press.Matches(0));
    Press.Begin(0,true);
    Press.Observe(0,false);
    Press.Observe(0,true);
    assert(!Press.Matches(0));
    for (int Next : {-1,1,2,3,4,5})
    {
        Press.Begin(0,true);
        Press.Observe(Next,true);
        Press.Observe(0,true);
        assert(!Press.Matches(0) && !Press.Matches(Next));
    }
    Press.Begin(-1,true);
    assert(!Press.Matches(-1) && !Press.Matches(0));
    Press.Begin(1,true);
    Press.Observe(1,true);
    assert(Press.Matches(1) && !Press.Matches(0));
    for (int Count : {1,2,5,6})
    {
        assert(Sector(0,0,Count)==-1);
        assert(Sector(.20,.20,Count,0)==-1);
        assert(Sector(std::numeric_limits<double>::quiet_NaN(),0,Count)==-1);
        assert(Step(-1,-1,Count)==Count-1 && Step(-1,1,Count)==0);
        for (int I=0;I<Count;++I)
        {
            const double A=I*6.283185307179586/Count;
            assert(Sector(std::sin(A),-std::cos(A),Count)==I);
            assert(Step(Step(I,-1,Count),1,Count)==I);
        }
    }
    assert(Sector(0,1,6)==3 && Sector(0,-1,6)==0);
    assert(Sector(0,1,1)==-1);
    assert(Sector(-1,0,2,1)==-1 && Sector(1,0,2,0)==-1);
    assert(Sector(0,1,2)==1 && Sector(0,-1,2)==0);
    assert(Sector(.51,-.86,6,0)==0 && Sector(.60,-.80,6,0)==1);
}

#include "../Source/UnwrittenLands/CoastFleck.h"
#include <cassert>
#include <cstdio>

int main()
{
    for (int sign : {-1,1})
    {
        double x=75.,y=0.;
        assert(Coast::SkirtLeg(10.*sign,0.,10.,75.,0.,1.,x,y));
        assert(x==0. && y==0.);
        x=75.;
        assert(Coast::SkirtLeg(0.,10.*sign,10.,75.,0.,1.,x,y));
        assert(x==150. && y==0.);
        x=75.;
        assert(Coast::SkirtLeg(-10.,10.*sign,10.,75.,0.,1.,x,y));
        assert(y*sign>0.);
        x=75.;
        y=0.;
        assert(Coast::SkirtLeg(10.*sign,0.,10.,50.,0.,1.,x,y));
        assert(x==25. && y==0.);
    }
    double x=55.,y=-47.;
    assert(!Coast::SkirtLeg(0.,0.,10.,55.,-47.,1.,x,y));
    assert(Coast::SkirtLeg(0.,0.,10.,55.,-47.,0.,x,y));
    assert(Coast::SkirtLeg(50.,0.,10.,55.,-47.,1.,x,y));
    assert(x==55. && y==-47.);
    std::puts("PASS immersed leg, relative slip, both shoulders and dry clearance");
}

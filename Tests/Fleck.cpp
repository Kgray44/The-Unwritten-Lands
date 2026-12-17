#include "../Source/UnwrittenLands/CoastFleck.h"
#include <cassert>
#include <cstdio>

int main()
{
    assert(Coast::SheddingRate(0.,1.,1.)==0.);
    assert(Coast::SheddingRate(.08,1.,1.)==0.);
    assert(Coast::SheddingRate(1.,0.,1.)==0.);
    assert(Coast::SheddingRate(1.,1.,0.)==0.);
    assert(Coast::SheddingRate(.4,1.,1.)<Coast::SheddingRate(.75,1.,1.));
    assert(Coast::SheddingRate(6.,1.,1.)==9.);
    assert(Coast::SheddingRate(1.,.5,.5)==2.25);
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

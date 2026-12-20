#include "../Source/UnwrittenLands/CoastFleck.h"
#include <cassert>
#include <cstdio>

int main()
{
    for (int i=-20;i<=20;++i)
    for (int j=-20;j<=20;++j)
    for (int k=0;k<=10;++k)
    {
        const double skew=i*.05,split=j*.05,crest=k*.1;
        double area=0.,original=0.;
        for (int p=0;p<4;++p)
        {
            const auto part=Coast::Fragment(p,skew,split,crest);
            const auto calm=Coast::Fragment(p,skew,split,0.);
            assert(part.Along>=calm.Along && part.Along>.30 && part.Along<=1.);
            assert(part.Across>.55 && part.Across<=1.);
            assert(part.Density>=calm.Density && part.Density>.40 && part.Density<=1.);
            const double r=1.-.16*p;
            const double face=r*r*(1.+crest*(p==0 ? .24 : .26));
            area+=face*part.Along*part.Across;
            original+=face;
        }
        assert(area>.49*original && area<.80*original);
    }
    std::puts("PASS four foam fragments within the original wet patch extents");
    assert(Coast::BubbleCoverage(0.,0.)==0.f);
    assert(Coast::BubbleCoverage(0.,3.)==1.f);
    assert(Coast::BubbleCoverage(4.5,3.)==.5f);
    assert(Coast::BubbleCoverage(9.,3.)==0.f);
    assert(Coast::BubbleCoverage(10.,3.)==0.f);
    assert(Coast::SharedBubbleAlpha(.47f,0.f)==.47f);
    assert(Coast::SharedBubbleAlpha(0.f,.47f)==0.f);
    const float A=Coast::SharedBubbleAlpha(.47f,.47f);
    assert(std::abs(1.f-(1.f-A)*(1.f-A)-.47f)<.015f);
    for (int i=0;i<=255;++i)
    {
        const float Alpha=i/255.f;
        float Last=0.f;
        for (int j=0;j<=100;++j)
        {
            const float Value=Coast::SharedBubbleAlpha(Alpha,.47f*Coast::BubbleCoverage(j*.09,3.));
            assert(Value>=Last && Value<=Alpha);
            Last=Value;
        }
        assert(Last==Alpha);
    }
    std::puts("PASS 256 opacity levels, shared bubble cores and smooth separation");
    assert(Coast::RiffleFoam(0.f,2.,100.,100.,.05)==0.f); // almost still
    assert(Coast::RiffleFoam(0.f,0.,3600.,3600.,.05)==0.f); // level turn
    assert(Coast::RiffleFoam(0.f,1.,3600.,5562.,.05)==0.f); // free acceleration
    assert(Coast::RiffleFoam(0.f,-1.,3600.,1638.,.05)==0.f); // climb
    assert(Coast::RiffleFoam(0.f,0.,3600.,1600.,.05)>.4f); // abrupt slowdown
    assert(Coast::RiffleFoam(.2f,.5,3600.,3600.,0.)==.2f);
    for (int hz : {24,30,60,120})
    {
        float froth=0.f;
        for (int i=0;i<hz/2;++i)
            froth=Coast::RiffleFoam(froth,4.5/hz,4900.,4900.,1./hz);
        assert(std::abs(froth-(1.-std::exp(-6.)))<1.e-6);
        const double Step=1./hz;
        // Six cm/s head loss is halfway through the response ramp.
        const float Half=Coast::RiffleFoam(0.f,3.*Step,4900.,4900.,Step);
        assert(std::abs(Half-.5*(1.-std::exp(-12.*Step)))<1.e-6);
        for (int i=0;i<hz;++i) froth=Coast::RiffleFoam(froth,0.,400.,400.,1./hz);
        assert(std::abs(froth-(1.-std::exp(-6.))*std::exp(-2.5))<1.e-6);
    }
    std::puts("PASS riffle onset, energy conversion and pool fade at 24/30/60/120 Hz");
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

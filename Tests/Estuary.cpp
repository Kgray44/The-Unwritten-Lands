#include "../Source/UnwrittenLands/CoastEstuary.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Coast;
    int n=0;
    for(double gain : {0.,.55,1.,2.})
    for(int sample=0;sample<720;++sample)
    {
        const double t=sample/30.;
        double last=-1.;
        for(int i=0;i<=100;++i)
        {
            const double d=-1.+.01*i;
            const double z=std::max(0.,-d-.29);
            const double tide=Runup(119.,-28.,t,d,gain);
            const double rise=.03;
            const double top=z+MouthShift(d,z,rise,tide);
            assert(std::isfinite(top));
            if(d<=-.69) assert(std::abs(top-z-rise)<1.e-6);
            if(d>=-.025) assert(std::abs(top-tide+.058)<1.e-6);
            if(i) assert(std::abs(top-last)<.055);
            last=top;
            ++n;
        }
    }
    std::printf("Estuary PASS %d tide samples\n",n);
}

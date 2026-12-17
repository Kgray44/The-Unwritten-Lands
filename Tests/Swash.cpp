#include "../Source/UnwrittenLands/CoastSwash.h"
#include <cassert>
#include <cstdio>

int main()
{
    for (double gain : {.32,1.,1.88})
    {
        double low=0.,high=0.;
        int retreats=0,rushes=0;
        for (int i=0;i<3600;i++)
        {
            const double t=i/60.;
            auto point=[&](double d,double reach=1.){
                return Coast::ShorePoint(73.+d*10.,-4.,t,d,gain,.65,true,reach);
            };
            assert(!point(-.1,0.).Wet && point(.1,0.).Wet);
            assert(point(6.).Height==point(6.,0.).Height);
            assert(point(1.6).Wet && !point(-1.3).Wet);
            const auto mid=point(0.);
            assert(mid.Wet==(mid.Height>0.));
            high=std::max(high,mid.Height);
            low=std::min(low,mid.Height);
            if (point(-.05).Wet) ++rushes;
            if (!point(.05).Wet) ++retreats;
        }
        assert(rushes>20 && retreats>20 && low<-.22*gain && high>.22*gain);
        std::printf("gain %.2f mean-line lift [%.3f,%.3f] m rush %d retreat %d\n",gain,low,high,rushes,retreats);
    }
}

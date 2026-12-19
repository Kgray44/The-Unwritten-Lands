#include "../../Source/UnwrittenLands/Wildlife/WildBark.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Wilds::Bark;
    int holds=0,routes=0,evade=0,unmoved=0;
    double least=1.e9;
    for(int j=0;j<32;++j)
    for(const double z:{42.,83.,141.,203.})
    {
        const double a=j*Circle/32.;
        const auto p=Surface(a,z);
        auto exact=Ring(a,z,z==42.?17.:z==83.?16.:z==141.?15.7:15.);
        assert(std::abs(p.X-exact.X)+std::abs(p.Y-exact.Y)+std::abs(p.Z-z)<1.e-7);
        const auto seam=Surface(a-Circle,z);
        assert(std::hypot(seam.X-p.X,seam.Y-p.Y)<1.e-6);
    }
    for (int i=0;i<256;++i)
    {
        const uint32_t key=Wilds::Scramble(i+8);
        Hold p{i*Circle/256.,59.+41.*Wilds::Unit(key)};
        if (!Clear(p)) continue;
        ++holds;
        Hold last=p;
        double path=0.;
        for (uint32_t step=0;step<96;++step)
        {
            const bool threat=step%4==1;
            const double away=p.Angle+Circle*.5;
            auto route=Choose(key,step,p,last,threat,false,away);
            if (route.Distance==0.) { ++unmoved; continue; }
            if (threat) ++evade;
            ++routes;
            path+=route.Distance;
            assert(route.Distance>=11. && Length(route.To,last)>=8.);
            assert(!threat || route.To.Height>=p.Height-4.);
            const auto metric=Measure(p,route.To,.8+step%3*.43,1.42,.82+step%5*.23);
            assert(metric.Travel>0. && std::isfinite(metric.Heading));
            for (int f=0;f<=80;++f)
            {
                const auto pose=Sample(p,route.To,.3,f/80.,1.,metric);
                assert(Clear(pose.At));
                assert(std::isfinite(pose.Facing) && pose.Effort>=0. && pose.Effort<=1.);
                const auto mid=Sample(pose.At,last,pose.Facing,0.,1.,metric);
                assert(mid.At.Height==pose.At.Height && mid.At.Angle==pose.At.Angle);
                assert(mid.Facing==pose.Facing);
                const double steps=Steps(metric.Travel);
                for (bool offset:{false,true})
                {
                    const double position=FootTime(pose.Step,steps,offset);
                    if (!f) assert(position==0.);
                    if (f==80) assert(std::abs(position-1.)<1.e-7);
                    assert(std::abs(position-pose.Step/steps)*metric.Travel<3.6);
                    if (pose.Turn<1.) assert(pose.Step==0.);
                }
                const auto bark=Surface(pose.At.Angle,pose.At.Height);
                assert(std::abs(bark.Z-pose.At.Height)<1.e-6);
            }
            last=p;
            p=route.To;
        }
        least=std::min(least,path);
    }
    std::printf("Squirrel %d valid starts, %d climbing legs, %d evasions, %d rests, least travel %.1f cm\n",holds,routes,evade,unmoved,least);
    assert(holds>95 && routes>holds*65 && evade>holds*10 && least>550.);
}

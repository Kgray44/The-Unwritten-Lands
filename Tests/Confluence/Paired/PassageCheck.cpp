#include "ReefPassage.h"
#include "ReefClearance.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace Expedition::Reef;
struct Site {std::uint64_t Key;int Xcm,Ycm,YawMilliDegrees,ScaleThousandths;bool Arch;};
int main()
{
    constexpr double Rad=3.14159265358979323846/180.;
    std::mt19937 Random(140);
    for(int i=0;i<3000;++i)
    {
        double angle=(int(Random()%720)-360)*Rad, turn=(int(Random()%720)-360)*Rad;
        double support=Support(angle,turn,245.,100.);
        for(int j=0;j<=400;++j)
        {
            double a=angle+turn*j/400.;
            assert(245.*std::abs(std::cos(a))+100.*std::abs(std::sin(a))<=support+1.e-8);
        }
    }
    int trials=0;
    for (int k : {770,1000,1180})
    for (int yaw=-180;yaw<=180;yaw+=5)
    {
        Site site{50,39218,-11298,yaw*1000,k,true};
        double c=std::cos(yaw*Rad),s=std::sin(yaw*Rad);
        auto point=[&](double x,double y) {return Point{site.Xcm+x*c-y*s,site.Ycm+y*c+x*s,50.};};
        auto test=[&](double lateral,double turn,bool sail)
        {
            Passage p{point(-3000.,lateral),point(3000.,lateral),double(yaw),turn,
                      245.,sail?130.:100.,60.,sail?380.:210.};
            return PassageHit<Site,Mosaic::ReefPrism>({&site,1},Mosaic::ArchPrisms,Mosaic::StackPrisms,p);
        };
        for (bool sail:{false,true})
        {
            assert(test(0.,0.,sail).Impact.Result==State::Clear);
            for (double y:{-500.,500.})
            {
                auto r=test(y,0.,sail);
                assert(r.SiteKey==50 && r.Impact.Time>0. && r.Impact.Time<.5);
                assert(c*r.Impact.Outward.X+s*r.Impact.Outward.Y<0.);
                ++trials;
            }
            // Both endpoint orientations would fit, intermediate beam can strike the piers.
            assert(test(0.,180.,sail).Impact.Result==State::Blocked);
            trials+=2;
        }
        site.Arch=false;
        assert(test(0.,0.,false).Impact.Result==State::Blocked);
        site.ScaleThousandths=0;
        assert(test(0.,0.,false).Impact.Result==State::Invalid);
        trials+=2;
    }
    std::printf("PASS %d transformed arch and stack tests plus 1203000 yaw support checks\n",trials);
}

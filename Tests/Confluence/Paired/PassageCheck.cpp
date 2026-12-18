#include "ReefPassage.h"
#include "ReefClearance.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <random>
using namespace Expedition::Reef;
struct Site {std::uint64_t Key;int Xcm,Ycm,YawMilliDegrees,ScaleThousandths;bool Arch;};
int main()
{
    constexpr double Rad=3.14159265358979323846/180.;
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    const Point Origin{};
    assert(ArcErrorCm(Origin,Origin,0.)==0.);
    assert(ArcErrorCm(Origin,Origin,5.)<0.);
    assert(ArcErrorCm(Origin,{1.,0.,0.},181.)<0.);
    assert(ArcErrorCm(Origin,{1.,0.,0.},Bad)<0.);
    assert(AccelerationErrorCm(-1.,1.)<0. && AccelerationErrorCm(1.,Bad)<0.);
    assert(AccelerationErrorCm(1.,0.)<0. && AccelerationErrorCm(Bad,1.)<0.);
    assert(AccelerationErrorCm(1600.,.1)==2.);
    int samples=0;
    for (double deg : {-180.,-135.,-35.,-1.e-7,0.,1.e-7,3.,90.,180.})
    {
        const auto At=[=](double f)
        {
            return Point{350.*std::cos(deg*Rad*f),350.*std::sin(deg*Rad*f),0.};
        };
        auto a=At(0.),b=At(1.);
        double bound=ArcErrorCm(a,b,deg);
        for(int n=0;n<=1000;++n)
        {
            double f=n/1000.;
            auto q=At(f);
            assert(std::hypot(q.X-std::lerp(a.X,b.X,f),q.Y-std::lerp(a.Y,b.Y,f))<=bound+1.e-9);
            ++samples;
        }
    }
    // The straight chord fits. Halfway through the port turn the keel is
    // 180 cm off that chord and the occupied beam overlaps a real pier.
    {
        Site arch{8,0,0,0,1000,true};
        Passage p{{-180.,0.,50.},{180.,0.,50.},0.,0.,240.,90.,35.,240.};
        auto run=[&](){return PassageHit<Site,Mosaic::ReefPrism>({&arch,1},
            Mosaic::ArchPrisms,Mosaic::StackPrisms,p).Impact.Result;};
        assert(run()==State::Clear);
        p.PathErrorCm=ArcErrorCm(p.StartKeelCm,p.EndKeelCm,180.);
        assert(run()==State::Blocked);
        p.PathErrorCm=AccelerationErrorCm(1200.,1.);
        assert(run()==State::Clear); // 150 cm deviation leaves 20 cm to the pier.
        p.PathErrorCm=AccelerationErrorCm(1360.,1.);
        assert(run()==State::Blocked); // exactly tangent at 170 cm
        p.PathErrorCm=AccelerationErrorCm(1440.,1.);
        assert(run()==State::Blocked);
        for(double error:{Bad,-1.,1.e9})
        {
            p.PathErrorCm=error;
            assert(run()==State::Invalid);
        }
        p.PathErrorCm=0.;
        p.StartKeelCm=p.EndKeelCm={0.,-180.,50.};
        assert(run()==State::Blocked);
    }
    std::printf("PASS %d equal-time arc samples and paired pier controls\n",samples);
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

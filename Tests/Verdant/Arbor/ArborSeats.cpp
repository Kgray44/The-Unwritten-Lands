// Offline view-clearance fixture. Read only the independently replayed stock
// transforms from Biosphere 44fed873. Never emit a placement to the game.
#include "StockFixture.h"
#include "Verdant/Biosphere/MixedStand.h"
#include "../../../Source/UnwrittenLands/Verdant/Arbor/MapleFit.h"
#include <limits>
#include <cstdio>
#include <iostream>
#include <string_view>

int main(int argc,char** argv)
{
    const StockFixture f;
    if (argc==2 && std::string_view(argv[1])=="--ground-cm")
    {
        double x=0.,y=0.;
        while (std::cin>>x>>y)
        {
            if (!std::isfinite(x+y) || std::abs(x)>5500. || std::abs(y)>9000.) return 7;
            std::printf("%.9f\n",100.*f.Ground(.01*x,.01*y));
        }
        return std::cin.eof() ? 0 : 8;
    }
    int count[3]={};
    int picks[3]={};
    for (const auto& t:f.Trees)
    {
        if (std::hypot(t.X+1.,t.Y-66.5)>20.5 && std::hypot(t.X-23.5,t.Y-.57)>20.5) continue;
        const auto x=unsigned(int(std::floor(t.X*100.+.5)));
        const auto y=unsigned(int(std::floor(t.Y*100.+.5)));
        const auto k=Coast::Scramble(x*0x8da6b343u ^ y*0xd8163841u)%3u;
        ++count[k];
        const auto choice=Verdant::Biosphere::ChooseMaple(f.Field,t.X,t.Y,t.Z,t.Roll,t.SX,t.SY,t.SZ);
        ++picks[int(choice)];
        if (choice!=Verdant::Biosphere::MapleChoice::Stock)
        {
            const Verdant::Arbor::Grove::Foot p{t.X,t.Y,t.Z,t.SX,t.SY};
            int reads=0;
            const auto floor=[&](double x,double y,double& z){ ++reads; z=f.Ground(x,y); return true; };
            if (k!=0 || !p.Supported(floor) || reads!=97) return 2;
            for (const auto& rock:f.Stones) if (!p.Clear(rock.X,rock.Y,rock.R)) return 3;
            auto raised=p;
            raised.PivotZ+=.01;
            if (raised.Supported(floor) || p.Clear(p.X,p.Y,.01) ||
                p.Clear(999.,999.,std::numeric_limits<double>::quiet_NaN())) return 4;
            for (int failure:{1,19,97})
            {
                reads=0;
                if (p.Supported([&](double x,double y,double& z){
                    return floor(x,y,z) && reads!=failure;
                })) return 5;
                reads=0;
                if (p.Supported([&](double x,double y,double& z){
                    floor(x,y,z);
                    if (reads==failure) z+=.50;
                    return true;
                })) return 6;
            }
        }
        std::printf("%d %d %u %d %.9f %.9f %.9f %.8f %.8f %.8f %.8f %.8f\n",
                    t.I,t.J,k,int(choice),t.X*100.,t.Y*100.,t.Z*100.,
                    Coast::Unit(f.Field.Seed,t.I,t.J,20)*360.,t.Roll,t.SX,t.SY,t.SZ);
    }
    return count[0]==17 && count[1]==18 && count[2]==11 &&
           picks[0]==44 && picks[1]==1 && picks[2]==1 ? 0 : 1;
}

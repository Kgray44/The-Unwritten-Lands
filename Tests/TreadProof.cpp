#include "CoastTread.h"
#include <cstdio>
#include <limits>
#define CHECK(expr) do { if (!(expr)) {std::printf("failed %s at %d\n",#expr,__LINE__);return 1;} } while(false)
int main()
{
    using namespace Coast;
    const FootSurface grass{0.,0.,1.,0.},stone{0.,1.,0.,0.},sand{1.,0.,0.,0.};
    const double nan=std::numeric_limits<double>::quiet_NaN();
    CHECK(!NewTread(0.,0.) && NewTread(0.,-1.) && !NewTread(2.1,2.) && NewTread(2.125,2.));
    CHECK(!NewTread(nan,1.) && NewTread(2.,3.));
    CHECK(TreadAt(stone,{},0.,0.,0.,0.,1).Body==0.);
    CHECK(TreadAt(stone,{},0.,0.,0.,680.,1).Body>0.);
    CHECK(TreadAt(stone,{},0.,nan,660.,0.,1).Water==0.);
    for (auto surface : {grass,stone,sand})
    {
        BootState sole;
        auto sound=[&](double now,double water,double wet)
        {
            const auto fx=PlantFoot(sole,surface,now,wet,0.,water,430.,0.);
            return TreadAt(surface,fx,sole.Wetness,water,430.,0.,42);
        };
        const auto dry=sound(1.,0.,0.),deep=sound(1.5,21.,0.),bank=sound(2.,0.,0.);
        const auto second=sound(2.5,0.,0.),later=sound(41.,0.,0.),rain=sound(42.,0.,1.);
        CHECK(!dry.Water && deep.Water>deep.Body && bank.Body>bank.Water);
        CHECK(deep.Water>bank.Water && bank.Water>second.Water && second.Water>later.Water && later.Water<.01);
        CHECK(rain.Water>later.Water && rain.BodyPitch<dry.BodyPitch);
        std::printf("dry/wade/bank/second/later/rain %.3f %.3f %.3f %.3f %.3f %.3f\n",
            dry.Water,deep.Water,bank.Water,second.Water,later.Water,rain.Water);
        for(int i=0;i<1000;++i)
        {
            const auto m=TreadAt(surface,{0.,.91},.91,(i%51)-5.,(i%52)*20.,(i%13)*65.,i);
            CHECK(m.Water>=0. && m.Body>=0. && m.Water+m.Body<=1.);
            CHECK(m.BodyPitch>=.65 && m.BodyPitch<=1.3 && m.WaterPitch>=.65 && m.WaterPitch<=1.3);
        }
    }
    CHECK(TreadAt(stone,{},0.,0.,430.,0.,5).Body>TreadAt(grass,{},0.,0.,430.,0.,5).Body);
    CHECK(TreadAt(stone,{},0.,0.,430.,0.,5).BodyPitch>TreadAt(sand,{},0.,0.,430.,0.,5).BodyPitch);
    std::puts("PASS tread response");
}

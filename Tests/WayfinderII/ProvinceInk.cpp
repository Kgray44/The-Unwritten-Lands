// Build separately with the Source/UnwrittenLands include directory.
#include "UI/WayfinderII/ProvinceInk.h"
#include <cassert>
#include <limits>

namespace Ink=WayfinderII::ProvinceInk;
namespace Survey=Ink::Survey;

int main()
{
    Survey::Result Map;
    Map.Layout=10;
    Map.Terrain=20;
    Map.Cells.resize(128*128);
    Map.Fine.assign(512*512,std::uint8_t(Survey::NonLand));
    Map.U=.625;
    Map.V=.375;
    auto Keep=[]{return true;};
    auto Put=[&](int X,int Y,Ink::Family F,double Height)
    {
        auto& C=Map.Cells[128*Y+X];
        Map.Coverage.Land+=16-C.Land;
        C.Land=16;
        C.HeightM=Height;
        for (int I=0;I<16;++I)
            Map.Fine[(Y*4+I/4)*512+X*4+I%4]=std::uint8_t(F);
    };
    // A corner, a narrow channel, and the sunlit and shaded sides of a ridge.
    Put(0,0,Ink::Family::Dune,1.);
    Put(30,40,Ink::Family::OldGrowth,30.);
    Put(60,60,Ink::Family::Meadow,40.);
    Put(61,60,Ink::Family::Meadow,60.);
    Put(62,60,Ink::Family::Meadow,40.);
    Ink::Profile Here{10,20,{}};
    auto& Sky=Here.Ground;
    Sky.Dry=true;
    Sky.X=Sky.Y=256.;
    Sky.Tenths[9]=140;
    const auto Plain=Ink::Paint(Map,10,20,&Here,Keep);
    assert(Plain && Plain->Angles && (*Plain->Angles)[9]==140);
    const auto& P=Plain->Pixels;
    assert(P.size()==128*128 && P[0].R>P[0].B && P[127].B>P[127].R);
    assert(P[60*128+60].R>P[60*128+62].R);
    assert(P[40*128+30].G>P[40*128+30].R);
    auto& Channel=Map.Cells[40*128+30];
    --Channel.Land;
    --Map.Coverage.Land;
    ++Channel.River;
    Map.Fine[(40*4)*512+30*4]=std::uint8_t(Survey::NonLand);
    const auto Wet=Ink::Paint(Map,10,20,nullptr,Keep);
    assert(Wet && !Wet->Angles && Wet->Pixels[40*128+30].B>P[40*128+30].B);
    assert(Wet->Pixels[0]==P[0]);
    int Calls=0;
    assert(!Ink::Paint(Map,10,20,nullptr,[&]{return ++Calls<4;}) && Calls==4);
    assert(!Ink::Paint(Map,11,20,nullptr,Keep));
    assert(!Ink::Paint(Map,10,21,nullptr,Keep));
    Map.Layout=11;
    const auto Identical=Ink::Paint(Map,11,20,nullptr,Keep);
    assert(Identical && Identical->Pixels==Wet->Pixels);
    const auto StaleLayout=Ink::Paint(Map,11,20,&Here,Keep);
    assert(StaleLayout && !StaleLayout->Angles);
    Here.Layout=11;
    Here.Terrain=21;
    const auto StaleGround=Ink::Paint(Map,11,20,&Here,Keep);
    assert(StaleGround && !StaleGround->Angles);
    Here.Terrain=20;
    Sky.Y=-256.;
    assert(!Ink::Paint(Map,11,20,&Here,Keep));
    Sky.Y=256.;
    Sky.Tenths[0]=901;
    assert(!Ink::Paint(Map,11,20,&Here,Keep));
    Channel.River=2;
    assert(!Ink::Paint(Map,11,20,nullptr,Keep));
    Channel.River=1;
    Channel.HeightM=std::numeric_limits<double>::quiet_NaN();
    assert(!Ink::Paint(Map,11,20,nullptr,Keep));
    Channel.HeightM=30.;
    Map.Fine[0]=std::uint8_t(Survey::NonLand);
    assert(!Ink::Paint(Map,11,20,nullptr,Keep));
    Map.Fine.clear();
    assert(!Ink::Paint(Map,11,20,nullptr,Keep));
}

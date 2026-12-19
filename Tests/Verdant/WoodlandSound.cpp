#include "Verdant/WoodlandSound.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Verdant::Sound;
    // Dry leaves and needles follow the measured sole site. Stone, open
    // water and soaked ground cannot insert a second brittle contact.
    unsigned played[4]{};
    for (int i=0;i<4096;++i)
    {
        const double roll=i/4096.,v=(i*513%4096)/4096.;
        auto dry=Sole(.49,.41,.23,.11,0.,1.,0.,roll,v);
        assert(dry.Clip>=0 && dry.Clip<4 && dry.Gain>=0.f && dry.Gain<.63f && dry.Pitch>.7f && dry.Pitch<1.21f);
        ++played[dry.Clip];
        assert(Sole(0.,0.,1.,0.,0.,1.,0.,roll,v).Clip==-1);
        assert(Sole(.5,.5,1.,0.,1.,1.,0.,roll,v).Clip==-1);
        assert(Sole(.5,.5,1.,0.,0.,0.,0.,roll,v).Clip==-1);
        assert(Sole(.5,.5,1.,0.,0.,1.,.01,roll,v).Clip==-1);
        assert(Sole(0.,.6,0.,.8,0.,1.,-10.,roll,v).Clip==2);
        auto damp=Sole(.6,0.,0.,0.,.5,1.,0.,roll,v);
        assert(damp.Clip==int(v>=.5) && damp.Gain<Sole(.6,0.,0.,0.,0.,1.,0.,roll,v).Gain);
    }
    assert(Sole(NAN,0.,0.,0.,0.,1.,0.,0.,0.).Clip==-1);
    for (unsigned count:played) assert(count>0);
    std::printf("4096 mixed dry steps clips=%u/%u/%u/%u PASS\n",played[0],played[1],played[2],played[3]);
    auto sun=Listen({0.,0.,0.,0.,0.,1.,70.,1.});
    auto pine=Listen({1.,.8,0.,.6,.3,.1,32.,1.});
    auto oak=Listen({1.,0.,.8,0.,0.,.1,32.,1.});
    auto wet=Listen({1.,0.,.8,0.,1.,.1,32.,1.});
    assert(sun.Wood==0 && sun.Upland==1 && sun.Grass==1);
    assert(pine.Grass==0 && pine.Cushion>.8f && pine.Crackle==0);
    assert(oak.Broadleaf>pine.Broadleaf && oak.Crackle>wet.Crackle && wet.Crackle==0);
    Verdant::Ecoregions::Community damp{};
    damp.Mud=1.f;
    auto mature=damp;
    mature.Shelter=mature.Age=mature.Closure=1.f;
    const auto forest=UnderTrees(1.,mature,0.f);
    assert(forest.Wind>.42f && forest.Wind<.44f && forest.Surf>.34f && forest.Surf<.36f);
    assert(UnderTrees(0.,mature,0.f).Wind==1.f && UnderTrees(NAN,mature,0.f).Surf==1.f);
    assert(UnderTrees(1.,mature,1.f).Surf==1.f);
    mature.Weights[unsigned(Verdant::Ecoregions::Family::Storm)]=1.f;
    assert(UnderTrees(1.,mature,0.f).Wind>forest.Wind);
    for (int i=0;i<=100;++i)
    {
        const auto less=UnderTrees(i*.01,mature,.2f);
        const auto more=UnderTrees((i+1)/101.,mature,.2f);
        assert(more.Surf<=less.Surf && more.Wind<=less.Wind);
    }
    assert(Listen({1.,0.,.8,0.,1.,.1,32.,1.},damp).Crackle==0.f);
    assert(Listen({1.,0.,.8,0.,0.,.1,32.,1.},damp).Cushion>oak.Cushion);
    for (int bits=0;bits<256;++bits)
    {
        auto at=[bits](int i){return double((bits>>i)&1);};
        auto m=Listen({at(0),at(1),at(2),at(3),at(4),at(5),at(6)*95.,at(7)});
        for (float v:{m.Wood,m.Grass,m.Broadleaf,m.Upland,m.Cushion,m.Crackle})
            assert(v>=0.f && v<=1.f);
        assert(m.Grass+m.Wood<=1.00001f && m.Broadleaf<=m.Wood);
        damp.Grass=damp.Exposure=damp.Rustle=damp.Crunch=float(at(4));
        m=Listen({at(0),at(1),at(2),at(3),at(4),at(5),at(6)*95.,at(7)},damp);
        for (float v:{m.Wood,m.Grass,m.Broadleaf,m.Upland,m.Cushion,m.Crackle})
            assert(v>=0.f && v<=1.f);
        assert(m.Grass+m.Wood<=1.00001f && m.Broadleaf<=m.Wood);
    }
    std::puts("WoodlandSound 256 limits and dry, wet, exposed and sheltered controls PASS");
}

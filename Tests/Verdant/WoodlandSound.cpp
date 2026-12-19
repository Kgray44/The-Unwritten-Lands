#include "Verdant/WoodlandSound.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Verdant::Sound;
    auto sun=Listen({0.,0.,0.,0.,0.,1.,70.,1.});
    auto pine=Listen({1.,.8,0.,.6,.3,.1,32.,1.});
    auto oak=Listen({1.,0.,.8,0.,0.,.1,32.,1.});
    auto wet=Listen({1.,0.,.8,0.,1.,.1,32.,1.});
    assert(sun.Wood==0 && sun.Upland==1 && sun.Grass==1);
    assert(pine.Grass==0 && pine.Cushion>.8f && pine.Crackle==0);
    assert(oak.Broadleaf>pine.Broadleaf && oak.Crackle>wet.Crackle && wet.Crackle==0);
    Verdant::Ecoregions::Community damp{};
    damp.Mud=1.f;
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

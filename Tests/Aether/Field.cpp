#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    auto a=convert(500000,500000,.7,1,500000);
    assert(a.useful==350000&&std::abs(a.heat-150000)<1e-8);
    assert(std::abs(a.useful/981-356.8)<.05&&std::abs(a.useful/4184-83.7)<.06&&a.useful/100==3500);
    std::cout<<a.useful/981<<" m, "<<a.useful/4184<<" C, "<<a.useful/100<<" s\n";
    for(int fps:{24,60,144}){
        double sum=0;
        for(int i=0;i<fps;++i)sum+=convert(500000,120,.7,1./fps,500000).useful;
        std::cout<<fps<<" Hz error "<<sum-84<<" J\n";
        assert(std::abs(sum-84)<1e-9);
    }
    for(double invalid:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(!convert(invalid,120,.7,1,500).debit&&!convert(500,120,.7,1,invalid).debit);
    Mill m;int core=300;
    assert(m.run(core,0)==600&&m.field==600&&m.buffer==100&&core==580&&m.heat==70&&m.lighting==150);
    assert(!m.run(core,0)&&!m.run(core,9)&&m.field==600&&!m.run(m.field,10));
    m.jammed=true;assert(!m.run(core,10));m.jammed=false;m.connected=false;
    assert(m.run(core,10)==600&&core==580&&!m.run(core,20));
    m={};core=600;m.buffer=600;assert(m.run(core,0)==150&&core==600);
    std::cout<<"PASS mill 600 = 150 + 280 + 70 + 100 J\n";
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c,{},practiceActor(c)).ok;};
    assert(act("awakening")&&act("prepared")&&act("equip")&&act("inspect")&&act("sketch"));
    assert(act("teach")&&!act("edit test 999999999999 1 1")&&!act("edit loop 12 0 -1"));
    assert(act("edit Return 12 4 -1")&&act("autumn")&&!act("autumn")&&act("advance 2"));
    assert(s.air.copy.spin==1&&s.air.pulse.spin==-1&&s.air.pulse.front(2)==6);
    Kestrel::AirFacts facts{1,1,10,{2,0,0},1,0,0,0,1};
    assert(s.air.sample(facts,{6,0,0},true).Wind.y>0);
    assert(act("cancel")&&!act("tempest")&&act("updraft")&&act("stow")&&act("advance 10"));
    assert(s.stock.core.joules==380&&s.air.left==10&&!s.air.sample(facts,{},false).Valid);
    auto inside=s.air.sample(facts,{0,0,20},true),outside=s.air.sample(facts,{40,0,20},true);
    assert(inside.Valid&&inside.Wind.z>3.9&&outside.Wind.z==0);
    std::cout<<"PASS front 6 m, column "<<inside.Wind.z<<" vs "<<outside.Wind.z<<" m/s\n";
    assert(s.restore(s.save())&&act("advance 10")&&!s.air.left);
    assert(act("custom")&&act("peak 2")&&!act("watts 3")&&act("watts 2"));
}

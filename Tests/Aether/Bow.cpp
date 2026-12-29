#include "Aether/BowLight.h"
#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach shore;auto& m=shore.model;
    BowLight light;
    Helm helm{32,17,true,true,true,true};
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        assert(shore.read({std::istreambuf_iterator<char>(input),{}},31,32,33,34));
        assert(m.stock.core.joules==590&&!light.light(m,helm,2300,true));
        std::cout<<"PASS cold bow charge, no restored helm lease\n";return 0;
    }
    assert(shore.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble"})assert(shore.command(c));
    assert(!shore.command("bow5"));
    for(int i=0;i<6;++i){
        auto bad=helm;
        if(!i)bad.world++;
        if(i==1)bad.craft++;
        if(i==2)bad.pilot=false;
        if(i==3)bad.exclusive=false;
        if(i==4)bad.attached=false;
        if(i==5)bad.clear=false;
        assert(!light.light(m,helm,0,false)&&!light.light(m,bad,1,true));
        assert(!light.light(m,helm,2,true)&&m.stock.core.joules==600);
    }
    assert(!light.light(m,helm,999,false));
    for(Id t=1000;t<2000;t++)assert(light.light(m,helm,t,true));
    assert(m.stock.core.joules==595&&light.light(m,helm,2000,true));
    auto passenger=helm;passenger.exclusive=false;
    assert(!light.light(m,passenger,2099,true)&&!light.light(m,helm,2100,true));
    assert(m.stock.core.joules==590);
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<shore.bytes();
    assert(!light.light(m,helm,3000,false));
    for(Id t=3001;t<33001;t+=1000)assert(light.light(m,helm,t,true));
    assert(!light.light(m,helm,33001,true)&&m.stock.core.joules==440);
    std::cout<<"PASS pilot only, curtain on passenger entry, exact 30 s cutoff\n";
}

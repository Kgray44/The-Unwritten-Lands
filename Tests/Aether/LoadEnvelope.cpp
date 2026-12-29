// Independent load envelope control. Link the production FirstLight.cpp.
#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
static bool act(Session& s,const std::string& cmd){return s.submit(s.log.size()+1,cmd).ok;}
int main(){
    int refused=0,limited=0,climbed=0;
    double worst=0;
    Session base;
    for(auto cmd:{"awakening","prepared","rig deck"})assert(act(base,cmd));
    for(int crates=0;crates<=4;++crates){
        if(crates)assert(act(base,"load"));
        for(bool trim:{false,true})for(int kg=40;kg<=140;++kg){
            Session s=base;
            if(trim)assert(act(s,"trim"));
            const auto before=s.save();
            const auto total=s.site.mass+kg;
            const auto maxN=std::max(s.site.liftLeft,s.site.liftRight)+kg*9.81*.5;
            if(!act(s,"board deck "+std::to_string(kg))){
                assert(maxN>1350&&!s.deck.busy()&&s.save()==before);
                ++refused;continue;
            }
            assert(std::abs(s.deck.leftN+s.deck.rightN-total*9.81)<1e-7);
            assert(act(s,"launch ship")&&!act(s,"unload")&&!act(s,"natural"));
            const int start=s.lift.source;
            const bool climb=act(s,"climb");
            assert(climb==(maxN*1.05<=1350));
            if(climb){
                ++climbed;
                auto split=s;
                assert(act(s,"advance 4"));
                for(int i=0;i<4;++i)assert(act(split,"advance 1"));
                assert(s.deck.heightCm==split.deck.heightCm&&s.lift.source==split.lift.source);
                const int pulses=(s.deck.heightCm-50)/5;
                assert(start-s.lift.source==40+pulses*int(std::ceil(.05*total*9.81/.8)));
            }else{
                ++limited;assert(start==s.lift.source&&s.deck.heightCm==50);
            }
            assert(act(s,"approach")&&!act(s,"climb")&&act(s,"advance 1000000000"));
            assert(!s.deck.aloft&&!s.deck.heightCm&&act(s,"leave deck"));
            worst=std::max(worst,std::abs(s.deck.heat+s.lift.source-2500.));
            assert(worst<1e-7);
            Session read;
            assert(read.restore(s.save()));
            for(int i=0;i<crates;++i)assert(read.stock.parent(301+i)==300);
            for(int i=0;i<crates;++i)assert(act(read,"unload"));
            assert(!act(read,"unload"));
        }
    }
    assert(refused+limited+climbed==1010);
    std::cout<<"PASS 1010 loads. Boarding refused "<<refused<<", level only "<<limited
             <<", climbs "<<climbed<<", max residual "<<worst<<" J\n";
}

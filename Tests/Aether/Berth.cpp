#include "Aether/FirstLight.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c).ok;};
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(in&&s.restore({std::istreambuf_iterator<char>(in),{}}));
        assert(s.site.mass==150&&s.site.canvas&&s.site.helm<0&&s.site.brakeJ==148&&
            s.site.incidentJ>0&&!s.site.energy()&&s.stock.core.joules==252);
        assert(act("unload")&&act("unload")&&!act("unload"));
        std::cout<<"PASS cold tether, two recovered loads and zero carried velocity\n";return 0;
    }
    for(auto cmd:{"awakening","prepared","equip","load","load","trim","hoist","set sail","port helm","advance 2"})assert(act(cmd));
    assert(!s.site.energy());
    auto other=s;
    assert(act("fairwind 0")&&act("advance 10"));
    assert(other.submit(other.log.size()+1,"starboard helm").ok);
    assert(other.submit(other.log.size()+1,"fairwind 0").ok);
    for(int i=0;i<10;++i)assert(other.submit(other.log.size()+1,"advance 1").ok);
    assert(s.site.yaw<0&&s.site.surge>0&&s.site.damperJ>0&&std::abs(s.site.yaw+other.site.yaw)<1e-8);
    assert(std::abs(s.site.energy()+s.site.damperJ-s.site.incidentJ)<1e-8);
    std::cout<<"PASS tether surge "<<s.site.surge<<" m yaw "<<s.site.yaw<<" rad input "<<s.site.incidentJ<<" J\n";
    assert(act("advance 1000000")&&!s.site.energy()&&act("dock")&&act("stow")&&s.canBookmark());
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<s.save();
}

#include "Aether/Reach.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach shore;
    auto& m=shore.model;auto& w=m.works;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(shore.read({std::istreambuf_iterator<char>(in),{}},31,32,33,34));
        assert(w.flue&&w.heatRoom==16&&m.site.fireJ==4960&&w.watching);
        assert(m.shelter(Exposure::measured(-2,.25))&&shore.tick(5000));
        assert(!w.watching&&w.packet.divertedG==1&&m.site.rainG==1&&m.site.wardJ==40);
        assert(w.heatRoom==40&&m.site.fireJ==4930);
        std::cout<<"PASS cold regulated hearth and rain trip\n";return 0;
    }
    assert(shore.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto cmd:{"inspect","sketch","recover","gather 101","assemble","equip","fit wheel","feed","advance 14","stow","ember",
                  "shield","arm garden","open flue","disconnect probe"})assert(shore.command(cmd));
    auto rain=Exposure::measured(1,1);
    assert(!m.shelter(rain)&&shore.tick(1000)&&m.site.fireJ==4980&&!w.heatRoom);
    assert(shore.command("attach probe")&&shore.tick(2000));
    auto before=shore.bytes();
    assert(!m.shelter({})&&!m.shelter(Exposure::measured(0,.249))&&!m.shelter(Exposure{0,1001}));
    assert(!shore.command("gutter1 0 1000")&&before==shore.bytes());
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<before;
    assert(m.shelter(rain)&&!m.shelter(rain)&&shore.tick(1000000000));
    assert(w.packet.divertedG==1&&w.heatRoom==40&&m.site.fireJ==4930&&m.site.wardJ==40);
    assert(shore.command("greenhouse")&&shore.tick(1000)&&m.site.waterHeatJ==20&&w.heatRoom==28);
    std::cout<<"PASS missing sensor, threshold, gutter, long interval and greenhouse heat\n";
}

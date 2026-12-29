#include "Aether/Reach.h"
#include "Character/ExplorerDrape.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Reach r;
    auto& s=r.model;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2],std::ios::binary);
        assert(in&&r.read({std::istreambuf_iterator<char>(in),{}},11,12,13,14));
        assert(s.trail.seconds==9&&!s.trail.armed&&s.stock.core.joules==570);
        assert(r.tick(8999)&&s.trail.seconds==1&&r.tick(1)&&!s.trail.seconds);
        assert(!s.trail.runoff(1)&&r.command("equip"));
        std::cout<<"PASS cold mantle expiry, no repeat impulse\n";return 0;
    }
    assert(r.open(11,12,13,14,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble","prime soles"})assert(r.command(c));
    assert(!r.command("pad15")&&!r.command("couple")&&!r.command("prime soles"));
    assert(!s.trail.preview(100,6,.04).impulse&&!s.trail.preview(100,NAN,.3).impulse);
    assert(!s.arrest(100,6,.4,[](auto){return false;})&&s.trail.armed);
    assert(s.arrest(100,6,.4,[](auto hit){
        return std::abs(hit.impulse-30)<1e-8&&std::abs(hit.heat-175.5)<1e-8;
    }));
    assert(!s.arrest(100,6,.4,[](auto){return true;})&&r.command("shed rain"));
    ExplorerDrape::Cloth plain{},covered{};
    ExplorerDrape::Frame f{};
    plain.Fit(100,90,0);covered=plain;
    f.Rain=1;plain.Expose(f,6);
    f.Rain-=s.trail.runoff(1);covered.Expose(f,6);
    assert(covered.Moisture[0]<plain.Moisture[0]&&covered.Moisture[0]>0);
    std::cout<<"PASS 30 Ns, 175.5 J removed, shoulder wetness "<<plain.Moisture[0]<<" vs "<<covered.Moisture[0]<<"\n";
    f.Sea=100;covered.Expose(f,6);assert(covered.Moisture[0]>.99);
    assert(r.tick(6000,false)&&s.trail.seconds==9);
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<r.bytes();
}

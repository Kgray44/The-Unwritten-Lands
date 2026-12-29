#include "Glide.h"
#include "Aether/Reach.h"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    Aether::Reach shore;
    auto& s=shore.model;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2],std::ios::binary);
        assert(shore.read({std::istreambuf_iterator<char>(input),{}},31,32,33,34));
        assert(s.wingMounted&&!s.wingReady&&s.wingShots==1&&s.stock.core.joules==585);
        assert(!Glide::pass(s,60,0).work&&shore.command("release wing")&&shore.command("equip"));
        std::cout<<"PASS cold wing, no replay\n";return 0;
    }
    assert(shore.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    for(auto c:{"inspect","sketch","recover","gather 101","assemble"})assert(shore.command(c));
    assert(!shore.command("charge wing",{false})&&!shore.command("wing15"));
    assert(shore.command("charge wing")&&!shore.command("charge wing")&&!shore.command("equip"));
    assert(!shore.command("detach core")&&!shore.command("disassemble"));
    for(int hz:{24,60,120})for(double rain:{0.,1.}){
        auto copy=s;
        auto r=Glide::pass(copy,hz,rain);
        assert(std::abs(r.kg-93.01)<1.e-7&&std::abs(r.work-(10.-5.*rain))<1.e-7);
        std::cout<<"Kestrel "<<hz<<" Hz rain "<<rain<<" load "<<r.kg<<" kg "<<r.work<<" J wake "<<r.impulse<<" Ns\n";
    }
    auto bad=s;
    assert(!Glide::pass(bad,60,NAN).work&&bad.wingReady);
    assert(bad.submit(bad.log.size()+1,"natural").ok&&!bad.wingMounted);
    assert(Glide::pass(s,60,0).work>9.99&&s.wingShots==1);
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<shore.bytes();
}

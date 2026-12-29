#include "Aether/DeckCrew.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
static bool act(Session& s,const std::string& cmd){return s.submit(s.log.size()+1,cmd).ok;}
static void check(const Session& s){
    const auto& d=s.deck;
    assert(s.yard.intact(s.stock));
    const double sum=d.kinetic(d.flightMass)+d.potential+d.gradeJ+d.heat+d.dissipated+s.lift.source-d.windJ;
    assert(std::abs(sum-2500)<1.e-7);
    if(!d.busy()){
        Session loaded;
        assert(loaded.restore(s.save())&&loaded.stock.graph==s.stock.graph&&loaded.yard.claims==s.yard.claims);
        assert(loaded.yard.provenance==s.yard.provenance&&s.yard.step==loaded.yard.step);
    }
}
static void finish(Session& s){
    assert(s.yard.check&&!s.deck.busy()&&s.deck.x>.5);
    assert(!act(s,"board deck 80")&&!act(s,"pack hull"));
    const auto power=s.lift.source;
    assert(act(s,"reset catches")&&s.lift.source==power-5&&!act(s,"reset catches"));
    assert(!s.submit(s.log.size()+1,"haul home",{false}).ok&&act(s,"haul home"));
    assert(!s.deck.x&&!s.deck.y&&act(s,"pack hull")&&!act(s,"pack hull"));
    assert(!s.stock.parent(810)&&!s.stock.parent(811)&&!s.stock.parent(814));
    for(Id item:{805,813,816})assert(s.stock.parent(item)==803);
    assert(act(s,"rig hull")&&s.lift.source==power-5&&!act(s,"strike deck"));
    assert(act(s,"pack hull")&&act(s,"natural")&&!act(s,"rig hull"));
    check(s);
    std::cout<<"PASS interrupted flight, cold proof pulse and pack "<<s.yard.report(s.stock)<<" | rig "<<s.lift.source<<" J\n";
}
int main(int argc,char** argv){
    Session s;
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream input(argv[2]);
        const std::string bytes{std::istreambuf_iterator<char>(input),{}};
        assert(!s.restore(bytes.substr(0,bytes.size()-2))&&s.restore(bytes));
        finish(s);return 0;
    }
    Session shore(1,2,3);
    assert(act(shore,"awakening")&&act(shore,"bank")&&!act(shore,"survey log"));
    for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101","assemble"})assert(act(s,c));
    assert(!s.submit(s.log.size()+1,"survey log",{},10).ok);
    const auto id=s.log.size()+1;
    assert(act(s,"survey log")&&s.submit(id,"survey log").ok&&!act(s,"survey log"));
    assert(!act(s,"rig deck")&&!act(s,"saw billet")&&!act(s,"land log"));
    assert(act(s,"sling log")&&!act(s,"saw billet"));
    check(s);
    assert(act(s,"return log")&&!act(s,"return log"));
    for(auto c:{"sling log","land log","saw billet"}){
        assert(act(s,c));check(s);
    }
    assert(!act(s,"saw billet")&&s.yard.sawLoss==44436);
    auto pinned=s;
    pinned.stock.graph.Nodes[Quartermaster::FindPack(pinned.stock.graph,811)].Pinned=true;
    assert(!act(pinned,"carve light")&&pinned.yard.claims==s.yard.claims);
    auto stout=s;
    for(auto c:{"carve stout","shape rudder","rig hull","board deck 80","invite aboard"})assert(act(stout,c));
    assert(!stout.submit(stout.log.size()+1,"sera accept deck",{},10).ok&&!stout.deck.guest);
    assert(std::abs(stout.site.mass-140.412)<1.e-8);
    for(auto c:{"carve light","shape rudder","ridge hull"}){assert(act(s,c));check(s);}
    assert(!act(s,"load")&&!act(s,"trim")&&std::abs(s.site.mass-107.676)<1.e-8);
    assert(!s.submit(s.log.size()+1,"pack hull",{},10).ok);
    auto damaged=s;
    damaged.yard.provenance[3].Facts.MassGrams++;
    assert(!act(damaged,"board deck 80")&&damaged.save().empty());
    assert(act(s,"block span")&&!act(s,"board deck 80")&&act(s,"clear span"));
    for(auto c:{"board deck 80","launch ship","spread sail","nose down","advance 2"})assert(act(s,c));
    assert(s.save().empty()&&!act(s,"pack hull")&&!act(s,"haul home"));
    check(s);
    auto safe=s;
    for(auto c:{"trim level","approach","advance 10","leave deck","haul home","pack hull"})assert(act(safe,c));
    check(safe);
    assert(act(s,"lost footing"));check(s);
    if(argc==3)std::ofstream(argv[2])<<s.save();
    finish(s);
}

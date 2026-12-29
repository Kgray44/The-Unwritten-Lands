#include "Aether/FirstSteps.h"
#include "Aether/Reach.h"
#include <fstream>
#include <iostream>
#include <cassert>
using namespace Aether;
static Reach fresh(){
    Reach r;
    assert(FirstSteps::page(r.model).empty());
    assert(r.open(31,32,33,34,{{},{300,0,0},{300,80,0},{480,0,0}}));
    return r;
}
static void step(Reach& r,const std::string& expected){
    auto& m=r.model;
    auto note=FirstSteps::next(m);
    if(note.action!=expected)std::cerr<<FirstSteps::page(m)<<" expected "<<expected<<"\n";
    assert(note.action==expected);
    const auto before=m.save();
    assert(!FirstSteps::page(m).empty()&&m.save()==before);
    const auto id=m.log.size()+1;
    Focus wall;wall.clear=false;
    assert(!m.submit(id,expected,{},10).ok&&(expected=="stow"||!m.submit(id,expected,wall).ok)&&before==m.save());
    assert(m.submit(id,expected).ok&&m.submit(id,expected).ok&&!m.submit(id,"bank").ok);
}
static void opening(Reach& r,bool manual){
    auto& m=r.model;
    assert(r.command(manual?"follow hand smooth":"follow scarred"));
    for(auto c:{"inspect","sketch","recover"})step(r,c);
    assert(!r.command("recover"));
    step(r,manual?"gather 102":"gather 101");
    if(manual){
        for(int cut=1;cut<=4;++cut){
            for(int i=0;i<cut;++i)step(r,std::array{"shape","mount","wind","grip"}[i]);
            auto image=r.bytes();
            Reach back;
            assert(!image.empty()&&back.read(image,31,32,33,34)&&back.model.winding.stage==cut);
            assert(back.command("cancel")&&back.model.stock.parent(102)==9&&back.model.stock.parent(41)==9);
            assert(r.command("cancel")&&r.model.stock.graph.Revision==back.model.stock.graph.Revision);
        }
        for(auto c:{"shape","mount","wind","grip"})step(r,c);
    }
    for(auto c:{"assemble","equip","light","aim","cast"})step(r,c);
    assert(m.stock.complete(manual?102:101)&&m.stock.core.joules==600);
}
static void finish(Reach& r){
    auto& m=r.model;
    assert(m.first.learned()&&m.first.paid==10&&m.first.wood==102&&!m.equipped&&m.stock.core.joules==590);
    assert(!r.command("study 0")&&!r.command("study 301")&&!r.command("study 01")&&!r.command("study 2x"));
    auto missing=r;
    assert(missing.command("remove focus")&&!missing.command("study 120"));
    step(missing,"fit focus");
    assert(missing.command("disassemble")&&missing.command("gather 102")&&missing.command("assemble"));
    assert(!missing.command("study 120"));
    for(int t=1;t<=300;++t){
        auto trial=r;
        assert(trial.command("study "+std::to_string(t)));
        const auto& p=trial.model.book.light;
        assert(p.watts==std::min(5,300/t)&&p.seconds==t&&p.request()<=300);
    }
    assert(r.command("study 120")&&m.book.copies.size()==1&&m.book.copies[0].light.watts==5);
    assert(m.book.share(m.air.draft).starts_with("leaf1 Homecoming 2 120 "));
    for(auto c:{"equip","light","aim","cast","steer","bind","stow"})step(r,c);
    assert(m.lamp==240&&m.stock.core.joules==350&&r.tick(60000)&&m.lamp==120);
    Reach back;
    assert(back.read(r.bytes(),31,32,33,34)&&back.model.binding==m.binding&&back.model.lampEdition==2);
    assert(back.command("unbind")&&!back.command("unbind")&&back.model.stock.core.joules==470);
    assert(r.tick(59999)&&m.lamp==2&&r.tick(1)&&!m.lamp);
    std::cout<<"PASS Homecoming 10 J measured, 300 budgets, 4 dry fit cuts, 240 J bound, 120 J recovered once, 470 J residual\n";
}
int main(int argc,char** argv){
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream in(argv[2]);std::string data((std::istreambuf_iterator<char>(in)),{});
        Reach r;
        assert(r.read(data,31,32,33,34));finish(r);return 0;
    }
    auto kept=fresh();
    assert(kept.command("follow scarred"));
    for(auto c:{"inspect","sketch","recover","gather 101"})step(kept,c);
    auto card=kept.model.cherryCard(true);
    for(const auto& row:card.Rows)if(row.Member.Ref.Item==101)
        assert(kept.command("keep 101 "+std::to_string(row.Member.Ref.History)+" "+std::to_string(card.Revision)));
    assert(!kept.model.picked&&FirstSteps::next(kept.model).action.empty()&&!kept.command("assemble"));
    assert(kept.command("natural")&&FirstSteps::page(kept.model).empty()&&!kept.command("follow hand smooth"));
    auto fast=fresh();opening(fast,false);
    assert(fast.tick(1999)&&fast.command("stow")&&!fast.command("study 60"));
    for(auto c:{"equip","light","aim","cast"})step(fast,c);
    assert(fast.tick(1000)&&fast.command("stow")&&!fast.command("study 60"));
    auto r=fresh();opening(r,true);
    assert(r.tick(1000)&&r.tick(1000)&&r.command("stow"));
    if(argc==3){std::ofstream(argv[2])<<r.bytes();return 0;}
    finish(r);
}

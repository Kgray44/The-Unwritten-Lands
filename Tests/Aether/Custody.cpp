#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session a(753,84),b(754,84);
    assert(a.stock.sources[0].natural!=b.stock.sources[0].natural);
    assert(Quartermaster::ValidateGraph(a.stock.graph)==Quartermaster::PackResult::Ready);
    auto run=[&](const char* c){return a.submit(a.log.size()+1,c,{},practiceActor(c)).ok;};
    for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101"})assert(run(c));
    assert(!run("recover")&&!a.stock.gather(41,a.stock.graph.Revision,44,true,true));
    const auto before=a.stock.graph;
    a.stock.graph.Nodes[Quartermaster::FindPack(a.stock.graph,44)].Pinned=true;
    auto locked=a.stock.graph;
    assert(!run("assemble")&&a.stock.graph==locked&&!a.bench.staff.Count);
    a.stock.graph=before;
    assert(run("assemble")&&a.stock.complete(101));
    const auto v=a.stock.core.revision;
    assert(run("detach core")&&run("equip")&&!run("light")&&run("stow")&&run("seat core"));
    assert(run("remove focus")&&run("equip")&&!run("cast")&&run("stow")&&run("fit focus"));
    assert(!a.submit(a.log.size()+1,"equip",{true,true,true,0,v}).ok);
    for(auto c:{"equip","light","aim","cast","steer","bind","stow","gift staff","advance 5"})assert(run(c));
    assert(!run("equip")&&!run("recharge")&&!run("unbind")&&!run("mill"));
    assert(!a.submit(a.log.size()+1,"sera return staff",{},9).ok);
    Session reader;
    assert(reader.restore(a.save())&&reader.stock.graph==a.stock.graph&&reader.stock.parent(900)==10);
    assert(reader.stock.core.joules==300&&reader.lamp==275&&reader.origin==753);
    assert(run("sera return staff")&&run("unbind")&&run("disassemble"));
    assert(a.stock.core.joules==575&&a.stock.parent(41)==9&&a.stock.parent(44)==32);
    assert(a.stock.sources[1].event.NaturalSource==a.stock.sources[1].natural);
    std::cout<<"PASS registered source, atomic stock, removable core, focus, gift, return 575 J\n";
}

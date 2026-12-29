#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    using namespace Quartermaster;
    Session s;
    auto act=[&](const char* cmd){return s.submit(s.log.size()+1,cmd,{},practiceActor(cmd)).ok;};
    assert(act("awakening")&&act("prepared")&&act("equip"));
    auto& g=s.stock.graph;
    auto& vessel=g.Nodes[FindPack(g,413)];
    vessel.Limits.MassGrams=12;
    assert(!act("mix")&&s.stock.parent(420)==410&&s.stock.parent(422)==30);
    vessel.Limits.MassGrams=13;
    assert(act("mix")&&EvaluateGraph(g).Loads[FindPack(g,413)].MassGrams==13);
    assert(act("expose")&&s.restore(s.save())&&act("write")&&act("advance 8"));
    assert(act("mix")&&act("expose")&&act("expose")&&act("write")&&act("advance 16")&&!act("mix"));
    auto totals=EvaluateGraph(g);
    assert(totals.Loads[FindPack(g,412)].MassGrams==26&&totals.Loads[FindPack(g,411)].MassGrams==2);
    assert(act("pendant")&&act("dedicate First Light")&&act("gift")&&!act("dedicate Mine")&&!act("petals"));
    g.Nodes[FindPack(g,417)].Pinned=true;
    assert(!act("sera chain")&&s.stock.parent(416)==414);
    g.Nodes[FindPack(g,417)].Pinned=false;
    assert(act("sera chain")&&act("sera remove gem")&&!act("sera petals")&&act("sera refit gem"));
    assert(act("sera petals")&&s.restore(s.save())&&s.site.dedication=="First Light"&&s.site.pendantJ==15);
    assert(s.stock.parent(414)==10&&s.stock.parent(416)==10&&s.stock.parent(417)==414);
    std::cout<<"PASS two physical pigment lots, full vessel rollback, wearer-only socket, chain custody and inscription\n";
}

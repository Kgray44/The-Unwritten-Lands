#include "Aether/FirstLight.h"
#include "Aether/Leaves.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s(45,66);
    Session controls;
    for(auto cmd:{"awakening","bank"})assert(controls.submit(controls.log.size()+1,cmd).ok);
    for(int i:{0,4})for(auto cmd:leaves[i].actions){
        assert(controls.submit(controls.log.size()+1,cmd).ok);
        if(i==0&&controls.bound){assert(controls.submit(controls.log.size()+1,"stow").ok);break;}
        if(controls.site.aurora)break;
    }
    assert(controls.site.aurora==40);
    auto act=[&](const char* command){return s.submit(s.log.size()+1,command).ok;};
    assert(!Observatory::fits(.5)&&Observatory::fits(0));
    assert(act("awakening")&&act("prepared")&&act("equip")&&!act("wire")&&act("bearing"));
    assert(!act("bearing")&&s.stock.parent(401)==400&&act("seat")&&s.restore(s.save()));
    assert(s.stock.parent(402)==400&&act("wire")&&act("jam gears")&&!act("turn ring"));
    assert(act("phase")&&act("turn ring")&&s.site.turns==1&&!act("aurora"));
    assert(act("align")&&s.site.turns==3&&!act("aurora"));
    assert(act("coil")&&act("coil")&&act("disconnect"));
    const auto charged=s.site.dc.cell.StoredJ;
    assert(!act("aurora")&&s.site.dc.cell.StoredJ==charged&&act("contact")&&act("aurora"));
    assert(s.site.dc.cell.StoredJ==charged-40&&!act("aurora")&&!act("turn ring"));
    assert(act("advance 17")&&s.restore(s.save())&&s.site.aurora==23&&act("advance 23"));
    assert(!s.site.aurora&&s.site.repairedBy==9&&s.stock.parent(403)==400&&s.site.bearing==4);
    std::cout<<"PASS Forge bearing, gear clash, separate supply, 23 s optical return, installed parts retained\n";
}

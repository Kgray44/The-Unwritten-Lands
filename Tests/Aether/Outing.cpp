#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    auto r=reactions(100,1.5,4,2);
    assert(r.left==613.125&&r.right==367.875&&r.work==1962);
    Lift rig;
    rig.partner=rig.sling=true;
    assert(rig.raise()&&!rig.install(1));
    rig.release();assert(!rig.install(9)&&rig.heat==1962&&rig.source==538);
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c,{},practiceActor(c)).ok;};
    assert(act("awakening")&&act("prepared")&&act("equip"));
    assert(act("invite beam")&&act("join")&&!act("lift")&&act("sling")&&act("lift"));
    assert(act("turn beam")&&!act("install")&&act("shift beam")&&!act("install"));
    assert(act("block span")&&!act("align beam")&&act("clear span")&&act("align beam"));
    assert(act("advance 53")&&s.lift.source==8&&s.lift.rack.Count==1);
    Session other;assert(other.restore(s.save()));
    assert(other.submit(other.log.size()+1,"advance 1").ok&&!other.lift.raised&&other.lift.heat==2500);
    assert(other.restore(s.save())&&other.submit(other.log.size()+1,"sera leave",{},10).ok&&!other.lift.raised);
    assert(!act("natural")&&act("install")&&!act("install"));
    assert(s.restore(s.save())&&Quartermaster::ValidInstallationReceipt(s.lift.receipt));
    assert(s.lift.receipt.Stack.Count==0&&s.lift.receipt.Assembly.Count==1);
    assert(!act("kindle")&&!act("earth")&&act("permit")&&act("kindle")&&act("dry")&&!act("dry")&&act("earth"));
    assert(act("sphere")&&!act("sphere")&&act("return")&&!act("return"));
    assert(act("freeze")&&!act("freeze")&&act("cross")&&!act("natural")&&act("advance 5")&&s.site.iceG&&s.site.crossing);
    assert(act("exit")&&act("advance 60")&&!s.site.iceG&&s.site.pondG==5000&&s.site.sinkJ==400000);
    assert(act("grow")&&act("grow")&&!act("grow")&&s.site.pondG+s.site.plantWaterG==5000);
    assert(!act("ring")&&act("coil")&&act("ring")&&!act("ring"));
    assert(!act("intercept")&&act("ward")&&act("intercept")&&s.site.reactionNs==10);
    assert(act("tower")&&!act("tower")&&!act("link")&&act("clear")&&act("link")&&!act("link"));
    assert(!act("gift")&&act("pendant")&&act("gift")&&!act("petals")&&act("sera chain")&&act("sera petals"));
    assert(act("mix")&&act("expose")&&s.restore(s.save())&&s.site.inkJ==8);
    assert(act("expose")&&act("write")&&act("advance 8")&&s.site.inkJ==8);
    assert(act("advance 8")&&!s.site.inkJ&&s.site.written&&s.site.replaced);
    assert(!act("aurora")&&act("bearing")&&act("seat")&&act("wire")&&act("align")&&!act("aurora"));
    assert(act("coil")&&act("coil")&&act("aurora")&&act("advance 15")&&s.restore(s.save()));
    assert(s.site.aurora==25&&act("advance 25")&&!s.site.aurora&&s.site.bearing==4);
    assert(!act("unload")&&act("load")&&s.site.liftRight>s.site.liftLeft);
    std::cout<<"PASS grip loads "<<r.left<<" / "<<r.right<<" N, "<<r.work<<" J, bearing, receipt and return fixtures\n";
}

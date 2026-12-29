#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c,{},practiceActor(c)).ok;};
    assert(act("awakening")&&act("prepared")&&act("equip"));
    assert(act("load")&&act("load")&&!act("hoist")&&s.stock.core.joules==600);
    assert(s.site.mass==150&&std::abs(s.site.liftRight-858.375)<1e-7);
    assert(act("trim")&&act("hoist")&&s.site.suspendedJ==148&&!act("unload")&&!act("natural"));
    assert(act("dock")&&s.site.brakeJ==148&&act("unload")&&act("unload")&&!act("unload"));
    assert(act("invite link")&&act("clear")&&!act("link")&&act("sera board")&&act("stream out"));
    assert(!act("link")&&act("stream in")&&act("clear")&&act("occupy")&&!act("link")&&act("vacate"));
    assert(act("invite link")&&act("sera board")&&act("clear")&&act("sera disconnect")&&!act("link"));
    assert(s.stock.parent(307)==305&&s.stock.core.joules==452);
    assert(act("invite link")&&act("sera board")&&act("clear"));
    const auto serial=s.log.size()+1;
    assert(act("link")&&s.submit(serial,"link").ok&&!act("link"));
    assert(s.restore(s.save())&&s.site.away&&s.site.guestAway&&s.stock.parent(307)==306&&s.stock.core.joules==402);
    assert(act("clear")&&act("stow")&&!act("link")&&s.stock.parent(307)==306);
    std::cout<<"PASS cargo reactions, 148 J captive hoist, consent, blocked arrival and one parcel transfer\n";
}

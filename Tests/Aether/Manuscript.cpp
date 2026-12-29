#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s;
    auto act=[&](const char* c){return s.submit(s.log.size()+1,c).ok;};
    assert(act("awakening")&&act("prepared")&&act("inspect")&&act("sketch"));
    assert(!act("inscribe Loop 5 0")&&!act("inscribe exploit 100000000000 42")&&!act("inscribe Bad 1 1 hidden"));
    assert(act("duplicate")&&act("inscribe Dusk 4 30")&&act("note Mill bend")&&act("pin")&&act("teach"));
    assert(act("recall 1")&&s.book.light.watts==5&&act("favorite")&&s.book.note=="Mill bend");
    assert(s.sharedLight.revision==2&&s.book.light.revision==4);
    assert(!s.submit(s.log.size()+1,"equip",{true,true,true,0,0,0,true,0,2}).ok);
    assert(act("equip")&&act("light")&&act("aim")&&!act("natural")&&!act("inscribe Sun 10 60"));
    assert(act("cast")&&act("steer")&&act("bind")&&s.lamp==120&&s.stock.core.joules==480);
    assert(act("inscribe Sun 10 60")&&act("advance 15")&&s.lamp==60);
    assert(act("natural")&&!act("advance 1")&&act("custom")&&act("peak 3"));
    assert(!act("favorite")&&act("weather 0")&&act("links 0")&&act("assist 0")&&act("alter 0"));
    assert(act("equip")&&!act("whisper")&&!act("invite beam")&&!act("freeze")&&act("clear")&&!act("link"));
    Session read;
    assert(read.restore(s.save())&&read.book.note==s.book.note&&read.lampEdition==4&&read.lampW==4);
    assert(read.sharedLight.name=="Dusk"&&read.book.light.name=="Sun");
    std::cout<<"PASS named editions, bookmark, independent shared revision, rule gates and bound 4 W load\n";
}

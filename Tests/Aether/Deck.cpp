#include "Aether/FirstLight.h"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace Aether;
int main(int argc,char** argv){
    Session s;
    auto run=[&](const char* c){return s.submit(s.log.size()+1,c).ok;};
    auto balanced=[&]{
        const auto& d=s.deck;
        assert(std::abs(d.pending+d.heat+d.potential+d.light+d.shade+s.lift.source-2500)<1.e-7);
    };
    if(argc==3&&std::string(argv[1])=="read"){
        std::ifstream file(argv[2],std::ios::binary);
        assert(s.restore({std::istreambuf_iterator<char>(file),{}}));
        balanced();
        assert(s.deck.built&&!s.deck.busy()&&s.deck.x==1&&s.deck.y==1&&s.deck.light==26);
        assert(!run("launch ship")&&!run("leave deck")&&!run("strike deck"));
        assert(run("advance 26")&&!s.deck.light);
        balanced();
        auto partial=s;
        assert(partial.submit(partial.log.size()+1,"charge rig").ok);
        assert(partial.submit(partial.log.size()+1,"advance 3").ok&&partial.save().empty());
        assert(!partial.submit(partial.log.size()+1,"board deck 100").ok);
        assert(partial.submit(partial.log.size()+1,"isolate rig").ok&&partial.stock.core.joules==570);
        assert(partial.lift.source==s.lift.source+24&&!partial.save().empty());
        assert(run("charge rig")&&run("advance 10")&&s.stock.core.joules==500&&s.deck.heat+double(s.lift.source)==2600);
        std::cout<<"PASS cold deck location, unoccupied, no fresh power or duplicate lamp\n";return 0;
    }
    assert(!run("rig deck")&&run("awakening")&&run("prepared")&&run("rig deck"));
    auto shaded=s;
    assert(shaded.submit(shaded.log.size()+1,"sun blind").ok&&shaded.lift.source==2480);
    assert(shaded.deck.opening(.8)==.25&&shaded.deck.opening(.2)==1&&shaded.deck.opening(NAN)==1);
    assert(shaded.submit(shaded.log.size()+1,"advance 20").ok&&shaded.deck.opening(.8)==1&&shaded.deck.heat==20);
    assert(!run("board deck 0")&&!run("board deck 100x")&&!run("board deck 141"));
    assert(!s.submit(s.log.size()+1,"board deck 100",{},10).ok);
    assert(run("board deck 100")&&!run("board deck 100")&&!run("natural")&&!run("equip"));
    assert(run("walk fore")&&!run("walk fore")&&run("walk left")&&!run("walk left"));
    assert(s.deck.rightN>s.deck.leftN&&s.save().empty()&&!s.canBookmark());
    assert(run("launch ship")&&!run("leave deck")&&!run("launch ship")&&!run("load"));
    auto loss=s;
    assert(loss.submit(loss.log.size()+1,"lost footing").ok&&!loss.deck.busy()&&!loss.deck.potential);
    auto low=s;
    assert(low.submit(low.log.size()+1,"advance 1000000").ok&&!low.deck.aloft&&low.deck.busy());
    assert(!low.submit(low.log.size()+1,"fly fore").ok&&low.submit(low.log.size()+1,"leave deck").ok);
    assert(!s.submit(s.log.size()+1,"fly fore",{false}).ok&&run("deck light")&&!run("deck light"));
    auto id=s.log.size()+1;
    assert(run("fly fore")&&s.submit(id,"fly fore").ok&&!s.submit(id,"fly aft").ok);
    assert(!run("land ship")&&!run("fly fore")&&run("advance 1")&&s.deck.east()==.5);
    balanced();
    assert(run("advance 1")&&run("fly right")&&run("advance 2")&&!run("fly right"));
    assert(run("land ship")&&run("leave deck")&&!run("leave deck"));
    balanced();
    std::cout<<"PASS "<<s.status()<<"\n";
    if(argc==3)std::ofstream(argv[2],std::ios::binary)<<s.save();
}

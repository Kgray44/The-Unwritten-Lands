// Independent of the full session runner. Build against the production
// deck without linking any process, transport or weather test helpers.
#include "Aether/AirDeck.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    int trials=0,catches=0;
    double worst=0;
    for(bool freeHeading:{false,true})for(int rider:{40,80,140})for(int x=-1200;x<=1200;x+=200)
    for(int y=-1200;y<=1200;y+=200)for(int direction:{-1,0,1}){
        AirDeck deck;
        Mooring hull;
        int source=2500;
        auto command=[&](std::string c){assert(deck.command(c,hull,source));};
        command("rig deck");
        command("board deck "+std::to_string(rider));
        command("launch ship");
        command("spread sail");
        if(freeHeading)command("free yaw");
        command("breeze "+std::to_string(x)+" "+std::to_string(y));
        command(direction<0?"turn port":direction?"turn starboard":"straight");
        auto split=deck;
        int remainder=source;
        deck.tick(12,source);
        for(int i=0;i<12;++i){
            const double before=split.dissipated;
            split.tick(1,remainder);
            assert(split.dissipated>=before-1e-9);
        }
        assert(remainder==source&&split.x==deck.x&&split.y==deck.y&&split.vx==deck.vx&&split.vy==deck.vy);
        assert(std::hypot(deck.vx,deck.vy)<=3);
        assert(deck.yaw==split.yaw&&deck.omega==split.omega&&deck.heightCm==split.heightCm);
        assert(std::abs(deck.omega)<=.6);
        if(!deck.aloft||deck.approaching)++catches;
        const double residual=deck.kinetic(deck.flightMass)+deck.dissipated-deck.windJ;
        assert(std::abs(residual)<1e-8);
        worst=std::max(worst,std::abs(residual));
        command("lost footing");
        assert(std::abs(deck.dissipated-deck.windJ)<1e-8&&std::abs(source+deck.heat-2500)<1e-8);
        ++trials;
    }
    std::cout<<"PASS "<<trials<<" wind cases including "<<catches<<" speed catches. Largest residual "<<worst<<" J\n";
}

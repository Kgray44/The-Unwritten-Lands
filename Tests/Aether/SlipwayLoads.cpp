// Independent static reactions for every integer pilot mass accepted by the helm.
#include "Aether/FirstLight.h"
#include <cassert>
#include <iostream>
using namespace Aether;
static bool act(Session& s,const std::string& c,Id actor=9){
    return s.submit(s.log.size()+1,c,{},actor).ok;
}
int main(){
    int boarded=0,accepted=0,climbed=0,flights=0;
    for(bool stout:{false,true}){
        Session base;
        for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101","assemble",
                    "survey log","sling log","land log","saw billet",stout?"carve stout":"carve light",
                    "shape rudder","ridge hull"})assert(act(base,c));
        const double hull=(stout?127476.:94740.)/1000.+12.+.936;
        for(int kg=40;kg<=140;++kg){
            auto pilot=base;
            const double half=.5*(hull+kg);
            const double aft=9.81*(half+.936*.4),bow=9.81*(half-.936*.4);
            const bool safe=aft<=1350;
            assert(act(pilot,"board deck "+std::to_string(kg))==safe);
            assert(pilot.stock.graph==base.stock.graph&&pilot.lift.source==2500);
            if(!safe){assert(!pilot.deck.busy());continue;}
            ++boarded;
            for(int extra:{0,60}){
                auto s=pilot;
                const double left=aft+extra*.35*9.81,right=bow+extra*.65*9.81;
                const double peak=std::max(left,right);
                if(extra){
                    assert(act(s,"invite aboard"));
                    assert(act(s,"sera accept deck",10)==(peak<=1350));
                    if(peak>1350){
                        assert(!s.deck.guest&&s.lift.source==2500&&s.stock.graph==base.stock.graph);
                        continue;
                    }
                    ++accepted;
                }
                assert(std::abs(s.deck.leftN-left)<1.e-8&&std::abs(s.deck.rightN-right)<1.e-8);
                assert(act(s,"launch ship"));
                const bool thrust=peak*1.05<=1350;
                assert(act(s,"climb")==thrust);
                climbed+=thrust;
                assert(act(s,"advance 3")&&act(s,"approach")&&act(s,"advance 10"));
                if(extra)assert(act(s,"sera release deck",10));
                assert(act(s,"leave deck")&&act(s,"pack hull"));
                assert(std::abs(s.lift.source+s.deck.heat-2500)<1.e-7&&s.yard.intact(s.stock));
                ++flights;
            }
        }
    }
    std::cout<<"PASS 202 pilot loads, "<<boarded<<" pilot admissions, "<<accepted
             <<" guest admissions, "<<climbed<<" climb grants in "<<flights<<" landings\n";
}

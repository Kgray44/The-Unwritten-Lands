#include "Aether/FirstLight.h"
#include "Aether/Leaves.h"
#include "Aether/LiftCard.h"
#include <cassert>
#include <iostream>
using namespace Aether;
int main(){
    Session s;
    auto doWork=[&](const char* c){assert(s.submit(s.log.size()+1,c).ok);};
    for(auto c:{"awakening","bank","inspect","sketch","recover","gather 101","assemble"})doWork(c);
    const auto lift=leaves[std::size(leaves)-1];
    assert(lift.actions.data()==liftSteps);
    auto inspect=[&](size_t index){return liftCard(s.yard,s.stock,index,true);};
    for(auto c:lift.actions){
        if(std::string_view(c)=="retire kit")break;
        doWork(c);
        if(std::string_view(c)=="loft log")assert(inspect(1).starts_with("#821"));
        if(std::string_view(c)=="clamp blank")
            assert(inspect(1+s.yard.shop.job.Done).find("on lathe")!=std::string::npos);
    }
    assert(s.yard.shop.proved&&inspect(0).find("5200 g fitted")!=std::string::npos);
    assert(liftCard(s.yard,s.stock,0,false).empty()&&inspect(8).empty());
    const auto before=s.save();
    for(size_t k=0;k<liftParts.size();++k)assert(!inspect(k).empty());
    assert(s.save()==before);
    for(int i=0;i<10;++i){
        for(auto c:{"retire kit","wind port","wind starboard","lace sail","prove coils"})doWork(c);
    }
    Session cold;
    assert(cold.restore(s.save())&&cold.stock.core.joules==490);
    const auto card=liftCard(cold.yard,cold.stock,1,true);
    assert(card==inspect(1)&&card.find("From #821")!=std::string::npos);
    assert(card.find("fitted 11 · removed 10")!=std::string::npos);
    std::cout<<"PASS Lift shop page sequence and ten rebuilds\n"<<card<<"\n";
}

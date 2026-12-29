#include "Aether/CompassBridge.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace Compass::World;
    Compass::Registry catalog;
    assert(Aether::Bridge::Register(catalog)&&catalog.Seal());
    Aether::Session s;
    bool store=true;
    Services services;
    services.Resolve=[](auto actor){return Permission{actor=="maker",false,1,{}};};
    services.Safe=[&](const auto&,const auto&){return s.safeRules();};
    services.Persist=[&](const auto&,const auto&,const auto&,const auto&){
        return store?Durability::Committed:Durability::NotCommitted;
    };
    Host host(catalog,{"bend",1,0,{},false},services);
    assert(host.Attach(Aether::Bridge::Consumer(s,"bend"))&&host.Require(Aether::Bridge::Key,{"Aether"}));
    Command cmd{"bend","opt",1,1,{{Aether::Bridge::Key,std::string("awakening")}}};
    assert(host.Submit(cmd,"maker",0).State==Status::Pending&&!s.awake);
    assert(host.Advance(1).at(0).State==Status::Accepted&&s.awake);
    assert(host.Submit(cmd,"maker",1).Replayed&&s.log.size()==1);
    cmd.ExpectedRevision=2;cmd.Operation="off";cmd.Changes.begin()->second=std::string("natural");
    assert(host.Submit(cmd,"guest",2).State==Status::Rejected);
    cmd.Operation="abort";store=false;
    assert(host.Submit(cmd,"maker",2).State==Status::Rejected&&s.awake&&s.log.size()==1);
    for(auto c:{"prepared","equip","light","aim"})assert(s.submit(s.log.size()+1,c).ok);
    cmd.Operation="wait";store=true;
    assert(host.Submit(cmd,"maker",3).State==Status::Pending);
    assert(s.submit(s.log.size()+1,"cancel").ok);
    assert(host.Advance(4).at(0).State==Status::Accepted&&!s.awake);
    assert(host.ForJoin("bend",1)->EffectiveTick==4);
    std::cout<<"PASS Compass host safe tick, rights, replay, rollback and join snapshot\n";
}

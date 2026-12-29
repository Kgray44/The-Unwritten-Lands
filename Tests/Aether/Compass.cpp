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
    assert(Aether::Bridge::Admit(host,s,"bend"));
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
    assert(s.tick==4);
    Command batch{"bend","personal",3,5,{{Aether::Bridge::Key,std::string("custom")},
        {"aether.peak",std::int64_t(4)},{"aether.complexity",std::int64_t(10)},
        {"aether.weather",false},{"aether.assist",false},{"aether.links",false},{"aether.alter",false}}};
    const auto before=s.save();
    store=false;
    assert(host.Submit(batch,"maker",5).State==Status::Rejected&&s.save()==before);
    store=true;batch.Operation="custom";
    assert(host.Submit(batch,"maker",6).State==Status::Accepted);
    assert(s.tick==6&&s.peak==4&&s.complexity==10&&!s.weather&&!s.links&&!s.assistance&&!s.alteration);
    assert(s.submit(s.log.size()+1,"equip").ok&&!s.submit(s.log.size()+1,"gust").ok);
    assert(s.submit(s.log.size()+1,"light").ok&&!s.submit(s.log.size()+1,"aim").ok);
    Aether::Session recovered;
    assert(recovered.restore(s.save())&&recovered.tick==6&&recovered.peak==4);
    batch.Operation="too much";batch.ExpectedRevision=4;batch.Changes["aether.peak"]=std::int64_t(61);
    assert(host.Submit(batch,"maker",7).State==Status::Rejected&&s.peak==4);
    auto later=*host.ForJoin("bend",1);
    later.EffectiveTick=9;
    Host sibling(catalog,later,services);
    assert(Aether::Bridge::Admit(sibling,s,"bend"));
    Command after{"bend","after-other-owner",later.Revision,10,{{"aether.peak",std::int64_t(6)}}};
    assert(sibling.Submit(after,"maker",10).State==Status::Accepted&&s.tick==10&&s.peak==6);
    assert(!s.weather&&!s.links&&s.complexity==10);
    std::cout<<"PASS Compass host safe tick, rights, replay, rollback and join snapshot\n";
}

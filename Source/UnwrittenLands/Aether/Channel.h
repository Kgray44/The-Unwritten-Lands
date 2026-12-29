#pragma once
#include "Reach.h"

namespace Aether {
// A single sampled float relay, powered by the installed cell. A discharge
// target is telemetry. Only a shaft grant can supply work.
struct Channel {
    Id world=0,terrain=0,socket=0;
    int segment=-1;
    double flow=0,along=0,depth=0;
    bool current=false;
    Result test(Reach& r,Focus f)const{
        auto& m=r.model;
        if(!f.allowed||!f.clear||!f.near||!f.aimed||!current||!world||!socket||
           m.stock.graph.World!=world||r.terrain!=terrain||m.host!=socket||
           segment<0||!(flow>0&&flow<=100000)||!(depth>.06&&depth<100)||
           !(along>=-100&&along<=100))
            return {false,"No current channel reading. Check depth and the fitted stream."};
        const bool surge=along<0||along>=1.5||depth>=.5;
        if(!m.relay(surge))return {false,"Fit the wheel, reconnect the probe and leave 11 J in the cell."};
        return {true,surge?"High or reversing water. Brake set and bell struck.":"Below trip point. Brake unchanged."};
    }
};

struct Turbine {
    template<class Owner>
    static Result prove(Reach& r,Id actor,Id serial,const FallLine::Site& current,Focus sight,bool supported,Owner owner){
        const auto& m=r.model;
        if(actor!=Custody::Maker||!serial||!sight.allowed||!m.awake||!r.viable()||
           !m.race.site.matches(current))return {false,"Survey both ends of this exact fall."};
        if(m.race.proof==serial)return {true,m.race.page()};
        if(!sight.near||!sight.clear||!sight.aimed||!supported||serial!=m.log.size()+1||
           (sight.expectedRules&&sight.expectedRules!=m.revision)||
           (sight.expectedStock&&sight.expectedStock!=m.stock.graph.Revision)||
           !m.race.accepts(current.span))return {false,"Check alignment, clearance and unused proof."};
        auto next=std::make_unique<Session>(m);
        bool staged=false;
        if(!owner([&](Confluence::Stroke s){
            if(staged)return false;
            staged=next->runWheel(s,true);return staged;
        })||!staged)return {false,"Check wheel, brake, sensor, disconnected leads and available water."};
        r.model=std::move(*next);
        return {true,r.model.race.page()};
    }
    template<class Owner>
    static Result run(Reach& r,Focus sight,Owner owner,bool store=false){
        if(!sight.clear||!sight.near||!sight.allowed||!sight.aimed||!r.viable())
            return {false,"Stand at the unobstructed runner."};
        auto next=r.model;
        bool staged=false;
        if(!owner([&](Confluence::Stroke s){
            if(staged)return false;
            staged=store?next.impound(s):next.runWheel(s);return staged;
        })||!staged)return {false,"Check fitted creek, intake, fall, brake and cell room."};
        r.model=std::move(next);
        if(store)return {true,"Header "+std::to_string(r.model.works.headerMl)+" mL. No shaft draw."};
        return {true,std::to_string(r.model.lastRun.millilitres)+" mL returned. 34 J to generator."};
    }
};

// Candidate publication is last. The native owner takes the required
// shaft work once, only after all receiving conditions have passed.
template<class Take>
Result openRace(Reach& r,Focus focus,Take take){
    auto& live=r.model;
    auto next=live;
    const auto before=live.site.dc.input;
    const auto result=next.submit(next.log.size()+1,"gate",focus);
    if(!result.ok)return result;
    const double joules=next.site.dc.input-before;
    if(!live.host||next.works.cycles!=live.works.cycles+1||
       !(joules>0&&joules<=.8*Works::potential)||!take(joules))
        return {false,"Shaft work refused. Header and cell unchanged."};
    live=std::move(next);
    return result;
}
}

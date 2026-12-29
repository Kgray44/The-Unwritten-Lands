#pragma once
// Optional consumer for Compass #135. No header from the draft is required on main.
#if defined(AETHER_WITH_COMPASS) && AETHER_WITH_COMPASS
#include "FirstLight.h"
#include "../Compass/WorldRules.h"
#include <memory>
namespace Aether::Bridge {
inline constexpr const char* Key="aether.profile";
struct Field {const char* name;const char* label;int initial,limit;};
inline constexpr Field settings[]={{"peak","Maximum input (W)",10,60},
    {"complexity","Maximum sweep (metre seconds)",96,144},{"weather","Local wind",1,1},
    {"links","Linked travel",1,1},{"assist","Companion invitations",1,1},{"alter","Material changes",1,1}};
inline std::string key(const Field& f){return std::string("aether.")+f.name;}
inline Compass::Result Register(Compass::Registry& registry){
    Compass::Definition d;
    d.Id=Key;d.Owner="Aether";d.Category="World rules";d.Label="Aether";
    d.Description="Natural suspends anchors. Changes wait for safe release.";
    d.Increase="Higher casting limits";d.Decrease="Lower casting limits";
    d.Recommendation="Awakening for first discovery";d.Cost="Finite energy and local effects";
    d.Type=Compass::Kind::Enumeration;d.Storage=Compass::Scope::SharedWorld;
    d.Activation=Compass::Timing::SafeTick;d.Permission=Compass::Authority::WorldAdmin;
    d.Default=std::string("natural");d.Recommended=std::string("awakening");
    for(auto name:RuleSet::names)d.Choices.emplace_back(name);
    if(auto r=registry.Add(d);!r)return r;
    d.Choices.clear();d.Visibility=Compass::Depth::Advanced;
    d.Dependencies={{Key,std::string("custom")}};
    for(const auto& f:settings){
        d.Id=key(f);d.Label=f.label;
        d.Description="Active in Custom. Stored values are dormant under presets.";
        d.Recommendation="Reset to the Custom default to restore this field.";
        d.Increase="Allow more work within available energy";
        d.Decrease="Restrict new actions without undoing completed work";
        d.Type=f.limit==1?Compass::Kind::Boolean:Compass::Kind::Integer;
        d.Limits.reset();d.Default=true;
        if(f.limit>1){
            d.Limits=Compass::Range{1.,double(f.limit),1.,0};
            d.Default=std::int64_t(f.initial);
        }
        d.Recommended=d.Default;
        if(auto r=registry.Add(d);!r)return r;
    }
    return Compass::Result::Success();
}
// Bound to one host-owned session for the lifetime of this world.
inline Compass::World::Participant Consumer(Session& live,std::string world){
    using Snapshot=Compass::World::Snapshot;
    using Result=Compass::Result;
    struct Change {Session before,after;};
    auto pending=std::make_shared<Change>();
    std::set<std::string> fields{Key};
    for(const auto& f:settings)fields.insert(key(f));
    auto read=[](const Snapshot& s)->std::optional<RuleSet>{
        RuleSet rules;
        rules.tick=s.EffectiveTick;
        auto pos=s.Rules.find(Key);
        if(pos!=s.Rules.end()){
            auto p=std::get_if<std::string>(&pos->second);
            if(!p||!rules.choose(*p))return {};
        }
        if(rules.profile=="custom")for(const auto& f:settings){
            auto entry=s.Rules.find(key(f));
            if(entry==s.Rules.end())continue;
            auto n=std::get_if<std::int64_t>(&entry->second);
            auto b=std::get_if<bool>(&entry->second);
            if(f.limit==1?(!b||!rules.edit(f.name,*b)):
                (!n||*n<1||*n>f.limit||!rules.edit(f.name,int(*n))))return {};
        }
        return rules;
    };
    auto matches=[read](const Session& m,const Snapshot& s){
        auto expected=read(s);
        if(!expected)return false;
        // An unrelated world participant can advance the shared tick
        // without changing the last Aether edit.
        if(m.tick>expected->tick)return false;
        expected->tick=m.tick;
        expected->revision=m.revision;
        return *expected==static_cast<const RuleSet&>(m);
    };
    return {"Aether",fields,
        [&,pending,matches,read,world](const Snapshot& a,const Snapshot& b){
            auto proposed=read(b);
            if(a.WorldId!=world||b.WorldId!=world||!matches(live,a)||!live.safeRules()||!proposed)
                return Result::Reject("Stale world or occupied anchor");
            pending->before=pending->after=live;
            auto& trial=pending->after;
            auto r=trial.submit(trial.log.size()+1,proposed->command());
            return r.ok?Result::Success():Result::Reject(r.reason);
        },
        [&,pending](const Snapshot&,const Snapshot&){
            if(live.save()!=pending->before.save())return Result::Reject("Session moved");
            live=pending->after;return Result::Success();
        },
        [&,pending](const Snapshot&,const Snapshot&){
            if(live.save()!=pending->after.save())return Result::Reject("Rollback needs reconciliation");
            live=pending->before;return Result::Success();
        },
        [&,matches,world](const Snapshot&,const Snapshot& b){
            return b.WorldId==world&&matches(live,b)?Result::Success():Result::Reject("Profile mismatch");
        }};
}
inline Compass::Result Admit(Compass::World::Host& host,Session& live,const std::string& world){
    auto participant=Consumer(live,world);
    auto fields=participant.Fields;
    if(auto r=host.Attach(std::move(participant));!r)return r;
    for(const auto& field:fields)if(auto r=host.Require(field,{"Aether"});!r)return r;
    return Compass::Result::Success();
}
}
#endif

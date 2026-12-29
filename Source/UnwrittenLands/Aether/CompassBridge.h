#pragma once
// Optional consumer for Compass #135. No header from the draft is required on main.
#if defined(AETHER_WITH_COMPASS) && AETHER_WITH_COMPASS
#include "FirstLight.h"
#include "../Compass/WorldRules.h"
#include <memory>
namespace Aether::Bridge {
inline constexpr const char* Key="aether.profile";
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
    return registry.Add(std::move(d));
}
// Bound to one host-owned session for the lifetime of this world.
inline Compass::World::Participant Consumer(Session& live,std::string world){
    using Snapshot=Compass::World::Snapshot;
    using Result=Compass::Result;
    struct Change {Session before,after;};
    auto pending=std::make_shared<Change>();
    auto profile=[](const Snapshot& s){
        auto pos=s.Rules.find(Key);
        if(pos==s.Rules.end())return std::string("natural");
        auto p=std::get_if<std::string>(&pos->second);
        return p?*p:std::string();
    };
    return {"Aether",{Key},
        [&,pending,profile,world](const Snapshot& a,const Snapshot& b){
            if(a.WorldId!=world||b.WorldId!=world||live.profile!=profile(a)||!live.safeRules())
                return Result::Reject("Stale world or occupied anchor");
            pending->before=pending->after=live;
            auto& trial=pending->after;
            auto r=trial.submit(trial.log.size()+1,profile(b));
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
        [&,profile](const Snapshot&,const Snapshot& b){
            return live.profile==profile(b)?Result::Success():Result::Reject("Profile mismatch");
        }};
}
}
#endif

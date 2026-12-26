#include "../../Source/UnwrittenLands/Compass/DomainContracts.h"
#include "../../Source/UnwrittenLands/Compass/WorldRules.h"
#include "../../Source/UnwrittenLands/Compass/Creation.h"
#include <cassert>
#include <iostream>

using namespace Compass;
struct MockParticipant {
    World::Snapshot Observed;
    bool FailCommit=false,FailReadback=false,FailRollback=false;
    unsigned CommitCount=0;
    World::Participant Bind(std::string name,const Id& key){
        World::Participant p;p.Name=std::move(name);p.Fields={key};
        p.Prepare=[](const World::Snapshot&,const World::Snapshot&){return Result::Success();};
        p.Commit=[this](const World::Snapshot&,const World::Snapshot& next){++CommitCount;Observed=next;return FailCommit?Result::Reject("failed after write"):Result::Success();};
        p.Rollback=[this](const World::Snapshot&,const World::Snapshot& prior){if(FailRollback)return Result::Reject("rollback failed");Observed=prior;return Result::Success();};
        p.Observe=[this](const World::Snapshot&,const World::Snapshot& current){
            return !FailReadback&&Observed.WorldId==current.WorldId&&Observed.Revision==current.Revision&&Observed.EffectiveTick==current.EffectiveTick&&Observed.Rules==current.Rules?
                Result::Success():Result::Reject("readback mismatch");
        };
        return p;
    }
};
int main(){
    const auto laws=Contracts::PhysicsCatalogue();
    assert(!laws.empty());const auto gravity=laws.front();
    std::vector<Contracts::ConsumerSupport> support;
    for(const auto& domain:gravity.Consumers)support.push_back({domain,gravity.Setting,gravity.Unit,1,Range{.5,35.,.01,3},true,true,true});
    auto d=Contracts::AdmitLaw(gravity,support);assert(d&&d->Default==Value(Units::StandardGravity)&&!d->LockEligible);
    auto partial=support;partial.pop_back();assert(!Contracts::AdmitLaw(gravity,partial));
    partial=support;partial[0].CanonicalUnit="ft/s2";assert(!Contracts::AdmitLaw(gravity,partial));
    partial=support;partial[0].Limits.Minimum=11.;assert(!Contracts::AdmitLaw(gravity,partial));
    Contracts::ReferenceAir air;auto rho=Contracts::Density(air,false);assert(rho&&std::abs(*rho-1.225)<.005);
    air.IndependentDensity=2.45;assert(!Contracts::Density(air,false)&&Contracts::Density(air,true)==2.45);
    Registry registry;assert(registry.Add(*d));assert(Contracts::RegisterCreation(registry,{"genesis.recipe.edit"}));assert(registry.Seal());
    World::Snapshot initial{"W",4,12,{{gravity.Setting,Value(Units::StandardGravity)}}};
    bool grounded=false,admin=true,changeEpoch=false,uncertainPersist=false;
    std::uint64_t epoch=1;unsigned persistence=0;
    World::Snapshot durable=initial;
    std::map<Id,World::DurableOperation> writes;
    World::Services services;
    services.Resolve=[&](std::string_view actor){
        if(changeEpoch)++epoch;
        return World::Permission{actor=="host"&&admin,actor=="host",epoch,{"physics.coordinated","genesis.recipe.edit"}};
    };
    services.Safe=[&](const World::Snapshot&,const Id&){return grounded;};
    services.Persist=[&](const World::Snapshot&,const World::Snapshot& next,const World::Command& cmd,const World::Receipt& receipt){
        ++persistence;durable=next;writes.emplace(cmd.Operation,World::DurableOperation{"host",cmd,receipt});
        return uncertainPersist?World::Durability::Unknown:World::Durability::Committed;
    };
    services.Lookup=[&](std::string_view operation)->std::optional<World::DurableOperation>{auto i=writes.find(std::string(operation));return i!=writes.end()?std::optional<World::DurableOperation>(i->second):std::nullopt;};
    World::Host host(registry,initial,services);assert(host.Require(gravity.Setting,gravity.Consumers));
    std::vector<MockParticipant> participants(gravity.Consumers.size());
    auto names=gravity.Consumers.begin();
    for(auto& p:participants){p.Observed=initial;assert(host.Attach(p.Bind(*names++,gravity.Setting)));}
    World::Command trial{"W","g1",4,20,{{gravity.Setting,2.4516625}},true,false};
    auto guest=host.Submit(trial,"guest",20);assert(guest.State==World::Status::Rejected&&persistence==0);
    trial.Operation="g2";
    assert(host.Submit(trial,"host",19).State==World::Status::Pending);
    assert(host.Submit(trial,"host",19).Replayed);assert(host.Advance(20).empty());
    grounded=true;auto completed=host.Advance(20);assert(completed.size()==1&&completed[0].State==World::Status::Accepted);
    assert(host.Current().Revision==5&&host.Current().EffectiveTick==20&&persistence==1&&host.Current().ModifiedPhysics);
    for(const auto& p:participants)assert(p.Observed.Rules==host.Current().Rules&&p.CommitCount==1);
    assert(host.Submit(trial,"host",20).Replayed&&persistence==1);
    auto reused=trial;reused.Changes[gravity.Setting]=3.;assert(host.Submit(reused,"host",20).State==World::Status::Rejected);
    auto stale=trial;stale.Operation="stale";assert(host.Submit(stale,"host",21).State==World::Status::Stale);
    auto reset=host.EarthReset("reset",21);assert(reset&&reset->RestoreEarth&&reset->Changes.at(gravity.Setting)==Value(Units::StandardGravity));
    participants.back().FailCommit=true;auto failed=host.Submit(*reset,"host",21);assert(failed.State==World::Status::Rejected&&persistence==1);participants.back().FailCommit=false;
    for(const auto& p:participants)assert(p.Observed.Rules==host.Current().Rules);
    reset=host.EarthReset("reset2",21);assert(reset);
    changeEpoch=true;assert(host.Submit(*reset,"host",21).State==World::Status::Rejected);changeEpoch=false;
    reset=host.EarthReset("reset3",21);assert(reset);
    uncertainPersist=true;assert(host.Submit(*reset,"host",21).State==World::Status::RecoveryRequired&&host.NeedsRecovery());
    assert(!host.ForJoin("W",0));assert(host.Reconcile(durable)&&!host.NeedsRecovery());
    assert(host.Current().Rules.at(gravity.Setting)==Value(Units::StandardGravity)&&host.Current().Revision==6&&!host.Current().ModifiedPhysics);
    assert(host.Submit(*reset,"host",21).Replayed);
    assert(host.ForJoin("W",0)&&!host.ForJoin("Other",0));

    Assistance::Category navigation{"Gameplay.Navigation.Depth",{"guided","assisted","manual"},"guided"};
    Assistance::Category sailing{"Gameplay.Sailing.Depth",{"easy","supported","trim"},"easy"};
    Assistance::Profile assistance;
    assert(Assistance::Set(navigation,assistance,"manual"));assert(Assistance::MigrateUnset({navigation,sailing},assistance,0));
    assert(assistance.at(navigation.Id)=="manual"&&assistance.at(sailing.Id)=="easy");
    auto restricted=Assistance::Resolve(sailing,assistance,{"trim"});assert(restricted.Effective=="trim"&&assistance.at(sailing.Id)=="easy");
    assert(Assistance::Resolve(sailing,assistance,{"easy","trim"}).Effective=="easy");
    assert(!Assistance::Resolve(navigation,assistance,{"guided"}).Effective);

    Creation::Draft draft;draft.Name="New island";draft.Recipe.Version=8;draft.Recipe.ForestVersion=1;
    unsigned creations=0;std::optional<Creation::Created> created;
    Creation::Owner owner;
    owner.Validate=[](const Creation::Draft& input){return input.Recipe.Version==8?Result::Success():Result::Reject("unknown actual generator");};
    owner.MakePreview=[](std::uint64_t t,const Creation::Draft& input){return std::optional<Creation::Preview>(Creation::Preview{t,input,123,456,"Coarse separate contour sample",false});};
    owner.Create=[&](std::string_view op,const Creation::Draft& input,const Creation::Preview& sample){
        ++creations;created=Creation::Created{std::string(op),"new-world",input,sample.TerrainDigest,sample.LayoutDigest,true,true};
        // Lost acknowledgement: caller must query instead of dispatching twice.
        return std::optional<Creation::Created>{};
    };
    owner.Lookup=[&](std::string_view operation){if(created&&created->Operation==operation)return created;return std::optional<Creation::Created>{};};
    Creation::Session creation(registry,owner,draft);
    auto ticket=creation.BeginPreview();assert(ticket);
    draft.Recipe.Seed=204;draft.CustomSeed=true;assert(creation.Edit(draft));
    auto staleSample=Creation::Preview{*ticket,Creation::Draft{},12,13,"old",false};assert(!creation.Attach(staleSample));
    assert(creation.PreviewNow());assert(!creation.Create("create-1")&&creations==1);assert(creation.Create("create-1")&&creations==1);assert(!creation.Create("create-2")&&creations==1);
    std::cout<<"Compass consumer quorum, world authority/replay/recovery, independent assistance and isolated creation contracts portable PASS\n";
}

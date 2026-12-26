#pragma once
#include "Settings.h"

namespace Compass::World {
struct Snapshot {
    std::string WorldId;
    std::uint64_t Revision=0,EffectiveTick=0;
    Values Rules;
    bool ModifiedPhysics=false;
};
struct Command {
    std::string WorldId,Operation;
    std::uint64_t ExpectedRevision=0,EarliestTick=0;
    Values Changes;
    bool Experimental=false,RestoreEarth=false;
};
inline bool Same(const Command& a,const Command& b){
    return a.WorldId==b.WorldId&&a.Operation==b.Operation&&a.ExpectedRevision==b.ExpectedRevision&&a.EarliestTick==b.EarliestTick&&a.Changes==b.Changes&&
        a.Experimental==b.Experimental&&a.RestoreEarth==b.RestoreEarth;
}
struct Permission {
    bool MayEdit=false,MayExperiment=false;
    std::uint64_t Epoch=0;
    std::set<std::string> Capabilities;
};
struct Participant {
    std::string Name;
    std::set<Id> Fields;
    // Every adapter sees the same effective tick and immutable before/after world.
    std::function<Result(const Snapshot&,const Snapshot&)> Prepare,Commit,Rollback,Observe;
};
enum class Status { Accepted, Pending, Rejected, Stale, Cancelled, RecoveryRequired };
struct Receipt {
    Status State=Status::Rejected;
    std::string Reason,Operation;
    std::uint64_t Revision=0,Tick=0;
    bool Replayed=false;
};
enum class Durability { Committed, NotCommitted, Unknown };
struct DurableOperation {std::string Actor;Command Request;Receipt Result;};
struct Services {
    // Resolve authenticated actor and authority outside the command body.
    std::function<Permission(std::string_view)> Resolve;
    std::function<bool(const Snapshot&,const Id&)> Safe;
    // Atomic world record + receipt + accounting transition. Unknown is a
    // recoverable admission stop, never blindly replayed or rolled back.
    std::function<Durability(const Snapshot&,const Snapshot&,const Command&,const Receipt&)> Persist;
    std::function<std::optional<DurableOperation>(std::string_view)> Lookup;
};

class Host {
    const Registry& Catalog;
    Services IO;
    Snapshot Active;
    std::map<std::string,Participant> Participants;
    std::map<Id,std::set<std::string>> Requirements;
    struct Known {std::string Actor;Command Request;Receipt Result;};
    std::map<std::string,Known> Receipts,Waiting;
    std::deque<std::string> ReceiptOrder,Queue;
    bool Recovery=false;
    static constexpr std::size_t Limit=128;
    Receipt Reply(const Command& cmd,Status status,std::string reason={})const{
        return {status,std::move(reason),cmd.Operation,Active.Revision,Active.EffectiveTick,false};
    }
    void Record(std::string actor,const Command& cmd,const Receipt& result){
        if(Receipts.size()>=Limit){Receipts.erase(ReceiptOrder.front());ReceiptOrder.pop_front();}
        ReceiptOrder.push_back(cmd.Operation);Receipts[cmd.Operation]={std::move(actor),cmd,result};
    }
    bool IsAuthorized(const std::string& actor,const Command& cmd,const Permission& p)const{
        if(actor.empty()||!p.MayEdit)return false;
        return !(cmd.Experimental||cmd.RestoreEarth)||p.MayExperiment||cmd.RestoreEarth;
    }
    bool SameAuthority(const std::string& actor,const Command& cmd,const Permission& original)const{
        auto updated=IO.Resolve(actor);
        return updated.Epoch==original.Epoch&&updated.Capabilities==original.Capabilities&&IsAuthorized(actor,cmd,updated);
    }
    bool IsShared(const Definition& d)const{return IsWorld(d.Storage)&&d.Permission==Authority::WorldAdmin&&d.Classification==Privacy::Ordinary;}
    Receipt Execute(const Command& cmd,const std::string& actor,std::uint64_t tick,bool canQueue){
        if(Recovery)return Reply(cmd,Status::RecoveryRequired,"Uncertain world persistence; reconcile from durable authority");
        if(!Catalog.Ready()||!IO.Resolve||!IO.Safe||!IO.Persist||Active.WorldId.empty())return Reply(cmd,Status::Rejected,"World services unavailable");
        if(cmd.WorldId!=Active.WorldId)return Reply(cmd,Status::Rejected,"World identity differs");
        if(cmd.ExpectedRevision!=Active.Revision||tick<Active.EffectiveTick)return Reply(cmd,Status::Stale,"Rules revision or simulation tick changed; request fresh comparison");
        if((cmd.Experimental&&cmd.RestoreEarth)||cmd.Changes.empty()||cmd.Changes.size()>1024||Active.Revision==std::numeric_limits<std::uint64_t>::max())
            return Reply(cmd,Status::Rejected,"Empty/oversized or exhausted revision");
        const auto permission=IO.Resolve(actor);
        if(!IsAuthorized(actor,cmd,permission))return Reply(cmd,Status::Rejected,"Not authorized by current host");
        auto next=Active;next.Revision++;next.EffectiveTick=std::max(tick,Active.EffectiveTick);
        std::set<std::string> domains;
        bool deferred=tick<cmd.EarliestTick;
        for(const auto& p:cmd.Changes){
            const auto* d=Catalog.Find(p.first);if(!d||!IsShared(*d)||!Catalog.ValidateValue(p.first,p.second))
                return Reply(cmd,Status::Rejected,"Not a supported shared field: "+p.first);
            if(!d->RequiredCapability.empty()&&!permission.Capabilities.count(d->RequiredCapability))
                return Reply(cmd,Status::Rejected,"Actor/world capability unavailable: "+p.first);
            if(d->Activation!=Timing::Immediate&&d->Activation!=Timing::SafeTick)
                return Reply(cmd,Status::Rejected,"Requires a separate world or migration: "+p.first);
            if(d->Experimental&&(!cmd.Experimental&&!cmd.RestoreEarth))return Reply(cmd,Status::Rejected,"Experimental laws require explicit opt-in");
            if(cmd.RestoreEarth&&(!d->Experimental||!d->Realistic||!SameValue(*d->Realistic,p.second)))
                return Reply(cmd,Status::Rejected,"Earth reset may change only admitted physical baselines");
            if(d->Activation==Timing::SafeTick&&!IO.Safe(Active,p.first))deferred=true;
            auto required=Requirements.find(p.first);
            if(required==Requirements.end()||required->second.empty())return Reply(cmd,Status::Rejected,"No admitted consumer set: "+p.first);
            for(const auto& domain:required->second){
                auto i=Participants.find(domain);
                if(i==Participants.end()||!i->second.Fields.count(p.first))return Reply(cmd,Status::Rejected,"Consumer unavailable: "+domain);
                domains.insert(domain);
            }
            next.Rules[p.first]=p.second;
        }
        next.ModifiedPhysics=false;
        for(const auto& p:next.Rules){const auto* d=Catalog.Find(p.first);
            if(d&&d->Experimental&&(!d->Realistic||!SameValue(p.second,*d->Realistic)))next.ModifiedPhysics=true;}
        if(cmd.RestoreEarth){
            for(const auto& p:Active.Rules){
                const auto* d=Catalog.Find(p.first);
                if(d&&d->Experimental&&d->Realistic&&!SameValue(p.second,*d->Realistic)&&!cmd.Changes.count(p.first))
                    return Reply(cmd,Status::Rejected,"Earth restoration must include every altered physical law");
            }
        }
        for(const auto& p:next.Rules){
            const auto* d=Catalog.Find(p.first);if(!d||!IsShared(*d))return Reply(cmd,Status::Rejected,"Invalid existing rule snapshot");
            if(!cmd.Changes.count(p.first))continue;
            for(const auto& dep:d->Dependencies){auto n=next.Rules.find(dep.Setting);
                if(n==next.Rules.end()||(dep.Equals&&!SameValue(n->second,*dep.Equals)))return Reply(cmd,Status::Rejected,"Missing shared prerequisite: "+dep.Setting);}
            for(const auto& dep:d->Conflicts){auto n=next.Rules.find(dep.Setting);
                if(n!=next.Rules.end()&&(!dep.Equals||SameValue(n->second,*dep.Equals)))return Reply(cmd,Status::Rejected,"Conflicting shared model: "+dep.Setting);}
        }
        if(deferred){
            if(canQueue){
                if(Waiting.size()>=Limit)return Reply(cmd,Status::Rejected,"Pending world operation limit");
                auto result=Reply(cmd,Status::Pending,"Unloaded/safe simulation tick required; no world write yet");
                Waiting.emplace(cmd.Operation,Known{actor,cmd,result});Queue.push_back(cmd.Operation);
            }
            return Reply(cmd,Status::Pending,"Unloaded/safe simulation tick required; no world write yet");
        }
        for(const auto& name:domains){const auto& owner=Participants.at(name);auto valid=owner.Prepare(Active,next);
            if(!valid)return Reply(cmd,Status::Rejected,name+": "+valid.Reason);}
        std::vector<std::string> touched;
        auto rollback=[&](){
            for(auto i=touched.rbegin();i!=touched.rend();++i){
                auto& owner=Participants.at(*i);
                if(!owner.Rollback(next,Active)||!owner.Observe(next,Active))Recovery=true;
            }
        };
        for(const auto& name:domains){
            const auto& owner=Participants.at(name);
            if(!SameAuthority(actor,cmd,permission)){
                rollback();return Reply(cmd,Recovery?Status::RecoveryRequired:Status::Rejected,"Host permission changed during prepare");
            }
            touched.push_back(name);
            auto applied=owner.Commit(Active,next);if(!applied){
                rollback();return Reply(cmd,Recovery?Status::RecoveryRequired:Status::Rejected,name+": "+applied.Reason);}
        }
        for(const auto& name:domains){const auto verified=Participants.at(name).Observe(Active,next);
            if(!verified){rollback();return Reply(cmd,Recovery?Status::RecoveryRequired:Status::Rejected,"Consumer readback failed: "+name);}
        }
        if(!SameAuthority(actor,cmd,permission)){rollback();return Reply(cmd,Recovery?Status::RecoveryRequired:Status::Rejected,"Permission changed before commit");}
        Receipt accepted{Status::Accepted,{},cmd.Operation,next.Revision,next.EffectiveTick,false};
        switch(IO.Persist(Active,next,cmd,accepted)){
        case Durability::Committed:Active=std::move(next);return accepted;
        case Durability::NotCommitted:rollback();return Reply(cmd,Recovery?Status::RecoveryRequired:Status::Rejected,"World persistence rejected");
        case Durability::Unknown:Recovery=true;return Reply(cmd,Status::RecoveryRequired,"Commit outcome uncertain; durable reconciliation required");
        }
        Recovery=true;return Reply(cmd,Status::RecoveryRequired,"Unknown durability outcome");
    }
public:
    Host(const Registry& catalog,Snapshot initial,Services service):Catalog(catalog),IO(std::move(service)),Active(std::move(initial)){}
    Result Attach(Participant participant){
        if(participant.Name.empty()||Participants.count(participant.Name)||participant.Fields.empty()||
           !participant.Prepare||!participant.Commit||!participant.Rollback||!participant.Observe)
            return Result::Reject("Invalid or duplicate world-domain adapter");
        for(const auto& id:participant.Fields){auto d=Catalog.Find(id);if(!d||!IsShared(*d))return Result::Reject("Domain attempted personal or unknown field");}
        auto name=participant.Name;Participants.emplace(name,std::move(participant));return Result::Success();
    }
    Result Require(const Id& field,std::set<std::string> participants){
        const auto* d=Catalog.Find(field);
        if(!d||!IsShared(*d)||participants.empty()||Requirements.count(field))return Result::Reject("Invalid or duplicate consumer declaration");
        Requirements.emplace(field,std::move(participants));return Result::Success();
    }
    const Snapshot& Current()const{return Active;}
    bool NeedsRecovery()const{return Recovery;}
    std::optional<Snapshot> ForJoin(std::string_view world,std::uint64_t knownRevision)const{
        if(Recovery||world!=Active.WorldId||knownRevision>Active.Revision)return std::nullopt;
        for(const auto& p:Active.Rules){const auto* d=Catalog.Find(p.first);
            if(!d||!IsShared(*d)||!Catalog.ValidateValue(p.first,p.second))return std::nullopt;}
        return Active;
    }
    // Call only after the durable owner resolves an uncertain operation.
    // All attached consumers must independently confirm the durable snapshot.
    Result Reconcile(const Snapshot& durable){
        if(!Recovery||durable.WorldId!=Active.WorldId||durable.Revision<Active.Revision||durable.EffectiveTick<Active.EffectiveTick)
            return Result::Reject("Invalid recovery snapshot identity or revision");
        for(const auto& p:durable.Rules){const auto* d=Catalog.Find(p.first);
            if(!d||!IsShared(*d)||!Catalog.ValidateValue(p.first,p.second))return Result::Reject("Invalid recovery rule");}
        for(const auto& p:Requirements)if(durable.Rules.count(p.first))for(const auto& name:p.second)
            if(!Participants.count(name)||!Participants.at(name).Observe(Active,durable))return Result::Reject("Recovery consumer mismatch: "+name);
        Active=durable;Recovery=false;return Result::Success();
    }
    Receipt Submit(const Command& cmd,std::string actor,std::uint64_t tick){
        if(cmd.Operation.empty()||!BoundedText(cmd.Operation,128))return Reply(cmd,Status::Rejected,"Operation ID required");
        for(const auto* known:{&Receipts,&Waiting}){
            auto i=known->find(cmd.Operation);if(i!=known->end()){
                if(i->second.Actor!=actor||!Same(i->second.Request,cmd))return Reply(cmd,Status::Rejected,"Operation identity reused");
                auto r=i->second.Result;r.Replayed=true;return r;
            }
        }
        if(IO.Lookup){
            auto prior=IO.Lookup(cmd.Operation);
            if(prior){
                if(prior->Actor!=actor||!Same(prior->Request,cmd)||prior->Result.Operation!=cmd.Operation)
                    return Reply(cmd,Status::Rejected,"Durable operation identity reused");
                if(prior->Result.State!=Status::Accepted||prior->Result.Revision>Active.Revision)
                    return Reply(cmd,Status::RecoveryRequired,"Durable receipt requires snapshot reconciliation");
                auto result=prior->Result;result.Replayed=true;return result;
            }
        }
        auto result=Execute(cmd,actor,tick,true);
        if(result.State!=Status::Pending&&result.State!=Status::RecoveryRequired)Record(std::move(actor),cmd,result);
        return result;
    }
    std::vector<Receipt> Advance(std::uint64_t tick){
        std::vector<Receipt> results;std::deque<std::string> keep;
        for(const auto& key:Queue){
            auto i=Waiting.find(key);if(i==Waiting.end())continue;
            auto result=Execute(i->second.Request,i->second.Actor,tick,false);
            if(result.State==Status::Pending){keep.push_back(key);continue;}
            results.push_back(result);
            if(result.State!=Status::RecoveryRequired){Record(i->second.Actor,i->second.Request,result);Waiting.erase(i);}
            else keep.push_back(key);
        }
        Queue=std::move(keep);return results;
    }
    Receipt Cancel(const std::string& operation,const std::string& actor){
        auto i=Waiting.find(operation);
        if(i==Waiting.end())return {Status::Rejected,"No pending operation",operation,Active.Revision,Active.EffectiveTick,false};
        if(actor!=i->second.Actor&&(!IO.Resolve||!IO.Resolve(actor).MayEdit))
            return Reply(i->second.Request,Status::Rejected,"Cancel requires operation author or host");
        auto result=Reply(i->second.Request,Status::Cancelled,"Cancelled before effective tick");
        Record(i->second.Actor,i->second.Request,result);Waiting.erase(i);return result;
    }
    std::optional<Command> EarthReset(std::string operation,std::uint64_t tick)const{
        Command cmd{Active.WorldId,std::move(operation),Active.Revision,tick,{},false,true};
        for(const auto& p:Active.Rules){const auto* d=Catalog.Find(p.first);
            if(d&&d->Experimental&&d->Realistic&&!SameValue(p.second,*d->Realistic))cmd.Changes.emplace(p.first,*d->Realistic);}
        if(cmd.Changes.empty())return std::nullopt;
        return cmd;
    }
};
}

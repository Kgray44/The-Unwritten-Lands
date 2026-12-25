#pragma once
#include "Registry.h"
#include <deque>

namespace Compass {
inline bool SameValue(const Value& a,const Value& b) {
    if(a.index()!=b.index())return false;
    if(auto n=std::get_if<double>(&a)){
        auto m=std::get<double>(b);
        return std::isfinite(*n)&&std::isfinite(m)&&std::abs(*n-m)<=1e-7*std::max({1.,std::abs(*n),std::abs(m)});
    }
    return a==b;
}
struct Adapter {
    std::function<std::optional<Value>(const Id&)> Read;
    std::function<Result(const Values&)> Prepare;
    std::function<Result(const Values&)> Commit;
    std::function<Result(const Values&)> Rollback;
    std::function<std::optional<Value>(const Id&)> Requested;
    // Optional owner classification for deferred effective mismatches. A saved
    // value may be inactive for a quality, method or capability prerequisite
    // rather than needing a restart. A missing answer preserves old behavior.
    std::function<std::optional<bool>(const Id&)> RestartPending;
};
using Adapters=std::map<std::string,Adapter>;
inline bool OwnerRestartPending(const Definition& d,const Adapter* a,const Value& effective,const Value& requested){
    if((d.Activation!=Timing::Restart&&d.Activation!=Timing::Reload)||SameValue(effective,requested))return false;
    if(a&&a->RestartPending){if(const auto pending=a->RestartPending(d.Id))return *pending;}
    return true;
}
struct Context {
    std::string ProfileId, WorldId;
    Scope ActiveScope=Scope::Profile;
    std::set<std::string> Capabilities;
    bool WorldAdmin=false, ServerAdmin=false, Developer=false;
    bool Experimental=false, SafeBoundary=false, CreatingWorld=false, MigrationReady=false, ConfirmedPreview=false;
    std::function<bool(const Definition&)> AuthorityCheck;
};
struct HistoryEntry {
    std::string Operation, Source;
    std::uint64_t Revision=0;
    Values Before, After;
};
struct Profile {
    std::string Key, Label;
    std::uint32_t Schema=1;
    Scope Storage=Scope::Profile;
    std::uint64_t Revision=0;
    Depth View=Depth::Simple;
    Values Overrides;
    Values Unknown;
    std::map<Id,std::uint64_t> BasePresets;
    Values InheritedBaseline;
    std::set<Id> Locks;
    std::vector<Id> Pins, Viewed, Changed;
    std::vector<std::string> SearchHistory;
    std::map<std::string,std::vector<Id>> PinGroups;
    std::deque<HistoryEntry> History;
};
struct Resolved {
    const Definition* DefinitionPtr=nullptr;
    Value Requested=false, Factory=false;
    std::optional<Value> Effective, Pending;
    std::string Reason, Source;
    bool Available=false, Modified=false, Restricted=false, RestartPending=false, Locked=false, Inherited=false;
};
struct ApplyResult {
    bool Ok=false, Replayed=false, RecoveryRequired=false;
    std::string Reason;
    std::uint64_t Revision=0;
    Values Effective, Deferred;
    std::set<Id> RestartRequired; // subset of Deferred whose owner confirms restart/reload
    explicit operator bool()const{return Ok;}
};

inline void RememberFront(std::vector<std::string>& list,std::string value,std::size_t limit=64) {
    list.erase(std::remove(list.begin(),list.end(),value),list.end());
    list.insert(list.begin(),std::move(value));
    if(list.size()>limit)list.resize(limit);
}
inline Result Authorized(const Definition& d,const Context& ctx,bool applying) {
    if(!d.RequiredCapability.empty()&&!ctx.Capabilities.count(d.RequiredCapability))
        return Result::Reject("Required capability unavailable: "+d.RequiredCapability);
    if(d.Permission==Authority::WorldAdmin&&(!ctx.WorldAdmin||ctx.WorldId.empty()||!IsWorld(ctx.ActiveScope)))
        return Result::Reject("World owner permission and world scope required");
    if(d.Permission==Authority::ServerAdmin&&!ctx.ServerAdmin)return Result::Reject("Server permission required");
    if(d.Permission==Authority::Developer&&!ctx.Developer)return Result::Reject("Developer access required");
    if(ctx.AuthorityCheck&&!ctx.AuthorityCheck(d))return Result::Reject("Permission changed");
    if(d.Experimental&&!ctx.Experimental)return Result::Reject("Experimental physics is separately opt-in");
    if(d.Activation==Timing::CreationOnly&&!ctx.CreatingWorld)return Result::Reject("Creation only; start a separate world");
    if(applying){
        if(d.Activation==Timing::SafeTick&&!ctx.SafeBoundary)return Result::Reject("Wait for an agreed safe simulation boundary");
        if(d.Activation==Timing::Migration&&!ctx.MigrationReady)return Result::Reject("Verified migration checkpoint required");
        if(d.Activation==Timing::ConfirmedPreview&&!ctx.ConfirmedPreview)return Result::Reject("Timed output preview must be confirmed by its owner");
    }
    return Result::Success();
}

class Session {
    const Registry& Catalog;
    Adapters& Owners;
    Profile& Personal;
    Context State;
    Values Draft, Base;
    std::set<Id> Inherit;
    struct EditState { Values Draft,Base;std::set<Id> Inherit; };
    std::deque<EditState> Back,Forward;
    struct Receipt {
        Values Payload;
        std::set<Id> Inherited;
        std::string ProfileId, WorldId;
        Scope ActiveScope, ProfileScope;
        ApplyResult Result;
    };
    std::map<std::string,Receipt> Receipts;
    std::deque<std::string> ReceiptOrder;
    std::uint64_t ObservedRevision;
    bool RecoveryNeeded=false;
    static constexpr std::size_t MaxHistory=64,MaxReceipts=128;
    EditState Snapshot()const{return {Draft,Base,Inherit};}
    void Restore(EditState s){Draft=std::move(s.Draft);Base=std::move(s.Base);Inherit=std::move(s.Inherit);}
    void RememberEdit(){Back.push_back(Snapshot());if(Back.size()>MaxHistory)Back.pop_front();Forward.clear();}
    const Adapter* Owner(const Definition& d)const{
        auto i=Owners.find(d.Owner);return i==Owners.end()?nullptr:&i->second;
    }
    std::optional<Value> Requested(const Definition& d,const Adapter* a)const {
        if(a){
            if(a->Requested){auto v=a->Requested(d.Id);if(v&&CheckValue(d,*v))return v;}
            if(a->Read){auto v=a->Read(d.Id);if(v&&CheckValue(d,*v))return v;}
        }
        return std::nullopt;
    }
    std::optional<Value> Proposed(const Id& id)const{
        auto pending=Draft.find(id);if(pending!=Draft.end())return pending->second;
        const auto* d=Catalog.Find(id);if(!d)return std::nullopt;
        const auto* owner=Owner(*d);
        if(owner&&owner->Read){const auto v=owner->Read(d->Id);if(v&&CheckValue(*d,*v))return v;}
        return std::nullopt;
    }
    Result Conditions(const Definition& d)const{
        for(const auto& dep:d.Dependencies){
            auto actual=Proposed(dep.Setting);
            if(!actual || (dep.Equals&&!SameValue(*actual,*dep.Equals)))return Result::Reject("Prerequisite: "+dep.Setting);
        }
        for(const auto& dep:d.Conflicts){
            auto actual=Proposed(dep.Setting);
            if(actual&&(!dep.Equals||SameValue(*actual,*dep.Equals)))return Result::Reject("Conflicts with "+dep.Setting);
        }
        return Result::Success();
    }
    void Cache(std::string id,Values p,const ApplyResult& r){
        if(Receipts.size()>=MaxReceipts){Receipts.erase(ReceiptOrder.front());ReceiptOrder.pop_front();}
        ReceiptOrder.push_back(id);Receipts.emplace(std::move(id),Receipt{std::move(p),Inherit,State.ProfileId,State.WorldId,State.ActiveScope,Personal.Storage,r});
    }
public:
    Session(const Registry& catalog,Adapters& adapters,Profile& profile,Context context)
        :Catalog(catalog),Owners(adapters),Personal(profile),State(std::move(context)),ObservedRevision(profile.Revision){}
    const Registry& Definitions()const{return Catalog;}
    const Profile& Preferences()const{return Personal;}
    const Values& Pending()const{return Draft;}
    const Context& CurrentContext()const{return State;}
    bool NeedsRecovery()const{return RecoveryNeeded;}
    void UpdateContext(Context ctx){State=std::move(ctx);}
    bool Dirty()const{return !Draft.empty();}
    Resolved Current(std::string_view id)const {
        Resolved out;const auto* d=Catalog.Find(id);out.DefinitionPtr=d;
        if(!d){out.Reason="Unknown setting";return out;}
        out.Requested=out.Factory=d->Default;out.Inherited=true;out.Source="Factory";
        const Adapter* a=Owner(*d);
        auto desired=Requested(*d,a);
        if(desired){out.Requested=*desired;out.Source="Owning system";}
        if(a&&a->Read){auto v=a->Read(d->Id);if(v&&CheckValue(*d,*v))out.Effective=*v;}
        auto past=Personal.Overrides.find(d->Id);
        if(past!=Personal.Overrides.end()&&desired&&SameValue(*desired,past->second)){out.Source="Explicit override";out.Inherited=false;}
        else {auto baseline=Personal.InheritedBaseline.find(d->Id);
            if(baseline!=Personal.InheritedBaseline.end()&&desired&&SameValue(*desired,baseline->second))out.Source="Preset baseline";}

        auto edit=Draft.find(d->Id);if(edit!=Draft.end())out.Pending=edit->second;
        out.Modified=!SameValue(out.Pending.value_or(out.Requested),d->Default);
        out.RestartPending=out.Effective&&desired&&OwnerRestartPending(*d,a,*out.Effective,*desired);
        out.Locked=Personal.Locks.count(d->Id)>0;
        if(!Catalog.Ready()){out.Reason="Registry not sealed";return out;}
        if(RecoveryNeeded){out.Reason="Previous transaction needs recovery";return out;}
        if(!a||!a->Read||!a->Prepare||!a->Commit||!a->Rollback||!desired||!out.Effective){
            out.Reason="Owning system not connected or effective value unavailable";return out;
        }
        if(State.ProfileId.empty()||State.ProfileId!=Personal.Key){out.Reason="Profile identity changed";out.Restricted=true;return out;}
        if(IsWorld(d->Storage)&&(!IsWorld(Personal.Storage)||Personal.Key!=State.WorldId)){
            out.Reason="Open the authorized world rules scope; local profile cannot store world law";out.Restricted=true;return out;
        }
        if(IsWorld(Personal.Storage)&&!IsWorld(d->Storage)){
            out.Reason="Personal choices stay outside the world scope";out.Restricted=true;return out;
        }
        if(auto r=Authorized(*d,State,false);!r){out.Reason=r.Reason;out.Restricted=true;return out;}
        if(auto r=Conditions(*d);!r){out.Reason=r.Reason;out.Restricted=true;return out;}
        out.Available=true;return out;
    }
    Result Edit(const Id& id,Value v){
        const auto current=Current(id);
        if(!current.Available)return Result::Reject(current.Reason);
        if(auto valid=Catalog.ValidateValue(id,v);!valid)return valid;
        if(Personal.Revision!=ObservedRevision)return Result::Reject("Profile changed; refresh before editing");
        if(current.Pending&&SameValue(*current.Pending,v)&&!Inherit.count(id))return Result::Success();
        if(!current.Pending&&SameValue(current.Requested,v))return Result::Success();
        RememberEdit();
        auto i=Base.find(id);if(i==Base.end())Base.emplace(id,current.Requested);
        Inherit.erase(id);
        if(SameValue(Base.at(id),v)){Draft.erase(id);Base.erase(id);}
        else Draft[id]=std::move(v);
        return Result::Success();
    }
    Result EditMany(const Values& changes){
        if(Personal.Revision!=ObservedRevision)return Result::Reject("Profile changed; refresh before editing");
        if(changes.empty())return Result::Success();
        auto old=Snapshot();
        for(const auto& p:changes){
            const auto* d=Catalog.Find(p.first);
            if(!d){Restore(std::move(old));return Result::Reject("Unknown setting: "+p.first);}
            if(d->Classification==Privacy::Consent||d->Classification==Privacy::Secret){
                Restore(std::move(old));return Result::Reject("Private permissions require explicit individual controls");
            }
            auto actual=Requested(*d,Owner(*d));
            auto valid=Catalog.ValidateValue(p.first,p.second);
            if(!actual||!valid){Restore(std::move(old));return Result::Reject("Unavailable or invalid field: "+p.first);}
            if(!Base.count(p.first))Base[p.first]=*actual;
            Inherit.erase(p.first);Draft[p.first]=p.second;
        }
        for(const auto& p:changes){
            auto current=Current(p.first);
            if(!current.Available){Restore(std::move(old));return Result::Reject(p.first+": "+current.Reason);}
        }
        for(const auto& p:changes)if(SameValue(Base.at(p.first),p.second)){Draft.erase(p.first);Base.erase(p.first);}
        Back.push_back(std::move(old));if(Back.size()>MaxHistory)Back.pop_front();Forward.clear();
        return Result::Success();
    }
    struct RestoreRow {Id Field;Value Before,After;bool Eligible=false;std::string Reason;};
    struct RestorePlan {std::uint64_t Revision=0;bool Inherited=false;std::vector<RestoreRow> Rows;Context OwnerContext;};
    Result Reset(const Id& id,bool inherit=false){
        const auto current=Current(id);if(!current.Available)return Result::Reject(current.Reason);
        if(Personal.Revision!=ObservedRevision)return Result::Reject("Stale profile");
        const auto& d=*current.DefinitionPtr;
        if(d.Classification==Privacy::Consent||d.Classification==Privacy::Secret)return Result::Reject("Use the individual privacy control");
        Value reset=d.Default;
        if(inherit){auto baseline=Personal.InheritedBaseline.find(id);
            if(baseline!=Personal.InheritedBaseline.end()&&Catalog.ValidateValue(id,baseline->second))reset=baseline->second;}
        if(current.Pending&&SameValue(*current.Pending,reset)&&Inherit.count(id)==static_cast<std::size_t>(inherit))return Result::Success();
        const bool tracksInheritance=d.Storage!=Scope::Device&&d.Storage!=Scope::Display&&d.Storage!=Scope::InputDevice&&d.Classification==Privacy::Ordinary;
        if(!current.Pending&&SameValue(current.Requested,reset)&&(!tracksInheritance||current.Inherited==inherit))return Result::Success();
        RememberEdit();if(!Base.count(id))Base[id]=current.Requested;Draft[id]=reset;
        if(inherit)Inherit.insert(id);else Inherit.erase(id);
        return Result::Success();
    }
    RestorePlan PreviewReset(std::string_view category,bool inherit=false)const{
        RestorePlan plan{Personal.Revision,inherit,{},State};
        for(const auto& id:Catalog.Order()){
            const auto* d=Catalog.Find(id);if(!d||(category.size()&&d->Category!=category))continue;
            const auto current=Current(id);Value after=d->Default;
            if(inherit){auto baseline=Personal.InheritedBaseline.find(id);if(baseline!=Personal.InheritedBaseline.end()&&Catalog.ValidateValue(id,baseline->second))after=baseline->second;}
            if(SameValue(current.Requested,after)&&current.Inherited==inherit&&!current.Pending)continue;
            auto reason=current.Reason;bool eligible=current.Available&&!current.Locked&&!IsWorld(d->Storage)&&!d->Experimental&&d->Classification!=Privacy::Consent&&d->Classification!=Privacy::Secret;
            if(!eligible&&reason.empty())reason=current.Locked?"Protected value":"Excluded from bulk reset";
            if(d->Classification==Privacy::Consent||d->Classification==Privacy::Secret)continue;
            plan.Rows.push_back({id,current.Requested,after,eligible,std::move(reason)});
        }
        return plan;
    }
    RestorePlan PreviewHistory(std::uint64_t revision,bool prior=true)const{
        RestorePlan plan{Personal.Revision,false,{},State};
        auto entry=std::find_if(Personal.History.begin(),Personal.History.end(),[&](const auto& h){return h.Revision==revision;});
        if(entry==Personal.History.end())return plan;
        for(const auto& p:prior?entry->Before:entry->After){
            const auto* d=Catalog.Find(p.first);if(!d||d->Classification==Privacy::Consent||d->Classification==Privacy::Secret)continue;
            const auto current=Current(p.first);
            const bool eligible=current.Available&&!current.Locked&&!IsWorld(d->Storage)&&!d->Experimental&&bool(Catalog.ValidateValue(p.first,p.second));
            plan.Rows.push_back({p.first,current.Requested,p.second,eligible,eligible?"":(current.Reason.empty()?"Protected or incompatible historical value":current.Reason)});
        }
        return plan;
    }
    Result StageRestore(const RestorePlan& plan,const std::set<Id>& reviewed){
        if(plan.Revision!=Personal.Revision||ObservedRevision!=Personal.Revision||plan.OwnerContext.ProfileId!=State.ProfileId||plan.OwnerContext.WorldId!=State.WorldId)return Result::Reject("Restore preview is stale");
        if(reviewed.empty())return Result::Reject("Select reviewed fields");
        const auto old=Snapshot();const auto back=Back;const auto forward=Forward;
        std::set<Id> seen;
        for(const auto& row:plan.Rows)if(reviewed.count(row.Field)){
            const auto current=Current(row.Field);const auto* d=current.DefinitionPtr;
            if(!row.Eligible||!d||!current.Available||current.Locked||IsWorld(d->Storage)||d->Experimental||
                d->Classification==Privacy::Consent||d->Classification==Privacy::Secret||!SameValue(row.Before,current.Requested)||!Catalog.ValidateValue(row.Field,row.After)||!seen.insert(row.Field).second){
                Restore(old);Back=back;Forward=forward;return Result::Reject("Restore field changed or is protected");
            }
            if(!Base.count(row.Field))Base[row.Field]=current.Requested;
            Draft[row.Field]=row.After;if(plan.Inherited)Inherit.insert(row.Field);else Inherit.erase(row.Field);
        }
        if(seen!=reviewed){Restore(old);Back=back;Forward=forward;return Result::Reject("Field absent from review");}
        for(const auto& id:seen)if(!Current(id).Available){Restore(old);Back=back;Forward=forward;return Result::Reject("Restoration conflicts with prerequisites");}
        Back.push_back(old);if(Back.size()>MaxHistory)Back.pop_front();Forward.clear();return Result::Success();
    }
    bool Undo(){if(Back.empty())return false;Forward.push_back(Snapshot());Restore(std::move(Back.back()));Back.pop_back();return true;}
    bool Redo(){if(Forward.empty())return false;Back.push_back(Snapshot());Restore(std::move(Forward.back()));Forward.pop_back();return true;}
    void Discard(){Draft.clear();Base.clear();Inherit.clear();Back.clear();Forward.clear();ObservedRevision=Personal.Revision;}
    void SetDepth(Depth value){Personal.View=value;}
    Result Pin(const Id& id,bool selected=true){
        auto* d=Catalog.Find(id);if(!d||!d->QuickAccess||d->Classification==Privacy::Secret||d->Classification==Privacy::Consent)
            return Result::Reject("Field not eligible for quick access");
        if(selected)RememberFront(Personal.Pins,id,128);
        else Personal.Pins.erase(std::remove(Personal.Pins.begin(),Personal.Pins.end(),id),Personal.Pins.end());
        return Result::Success();
    }
    Result OrderPins(const std::vector<Id>& order){
        if(order.size()!=Personal.Pins.size()||std::set<Id>(order.begin(),order.end())!=std::set<Id>(Personal.Pins.begin(),Personal.Pins.end()))
            return Result::Reject("Ordered list must contain exactly current pins");
        Personal.Pins=order;return Result::Success();
    }
    Result SetPinGroup(std::string name,const std::vector<Id>& fields){
        if(name.empty()||!BoundedText(name,128)||fields.empty()||fields.size()>128||
            (!Personal.PinGroups.count(name)&&Personal.PinGroups.size()>=64))return Result::Reject("Invalid or oversized pin group");
        std::set<Id> seen;
        for(const auto& id:fields){const auto* d=Catalog.Find(id);
            if(!d||!d->QuickAccess||d->Classification==Privacy::Consent||d->Classification==Privacy::Secret||!seen.insert(id).second)return Result::Reject("Pin group contains an ineligible or repeated field");}
        Personal.PinGroups[std::move(name)]=fields;return Result::Success();
    }
    Result RemovePinGroup(const std::string& name){return Personal.PinGroups.erase(name)?Result::Success():Result::Reject("Pin group not found");}
    Result Lock(const Id& id,bool value=true){
        auto* d=Catalog.Find(id);if(!d||!d->LockEligible||d->Experimental||d->Classification==Privacy::Consent||d->Classification==Privacy::Secret)
            return Result::Reject("Field cannot be protected from restoration/presets");
        if(value)Personal.Locks.insert(id);else Personal.Locks.erase(id);return Result::Success();
    }
    void View(const Id& id){const auto* d=Catalog.Find(id);if(d&&(d->Classification==Privacy::Ordinary||d->Classification==Privacy::LocalOnly))RememberFront(Personal.Viewed,id);}
    std::vector<SearchHit> Search(std::string_view query,bool remember=true){
        if(remember&&!query.empty()&&BoundedText(query,256))RememberFront(Personal.SearchHistory,std::string(query),32);
        return Catalog.Search(query,Personal.View);
    }
    void ClearPrivateHistory(){Personal.Viewed.clear();Personal.Changed.clear();Personal.SearchHistory.clear();Personal.History.clear();}
    struct PendingGroup {Authority Permission;Timing Activation;std::vector<Id> Fields;};
    std::vector<PendingGroup> PendingGroups()const{
        std::vector<PendingGroup> groups;
        for(const auto& id:Catalog.Order())if(Draft.count(id)){
            const auto* d=Catalog.Find(id);if(!d)continue;
            auto i=std::find_if(groups.begin(),groups.end(),[&](const auto& g){return g.Permission==d->Permission&&g.Activation==d->Activation;});
            if(i==groups.end()){groups.push_back({d->Permission,d->Activation,{}});i=std::prev(groups.end());}
            i->Fields.push_back(id);
        }
        return groups;
    }
    ApplyResult ApplySelected(std::string operation,const std::vector<Id>& fields,std::string source="Manual"){
        const std::set<Id> selected(fields.begin(),fields.end());
        ApplyResult reject;reject.Revision=Personal.Revision;reject.Reason="Select a valid reviewed transaction group";
        if(selected.empty()||selected.size()!=fields.size())return reject;
        for(const auto& key:selected)if(!Draft.count(key))return reject;
        auto previous=Snapshot();auto remaining=previous;
        for(auto i=Draft.begin();i!=Draft.end();){
            if(selected.count(i->first)){remaining.Draft.erase(i->first);remaining.Base.erase(i->first);remaining.Inherit.erase(i->first);++i;}
            else{Base.erase(i->first);Inherit.erase(i->first);i=Draft.erase(i);}
        }
        auto result=Apply(std::move(operation),std::move(source));
        // A replay is an old receipt, not this staged selection's commit.
        // Preserve the current draft (including unselected fields) on replay.
        if(result.Ok&&!result.Replayed)Restore(std::move(remaining));else Restore(std::move(previous));
        return result;
    }
    ApplyResult Apply(std::string operation,std::string source="Manual"){
        ApplyResult result;result.Revision=Personal.Revision;
        if(!BoundedText(operation,128)||operation.empty()){result.Reason="Operation identity required";return result;}
        auto previous=Receipts.find(operation);
        if(RecoveryNeeded){result.Reason="Recovery required";result.RecoveryRequired=true;return result;}
        if(previous!=Receipts.end()){
            const auto& receipt=previous->second;
            if(State.ProfileId!=Personal.Key||State.ProfileId!=receipt.ProfileId||State.WorldId!=receipt.WorldId||
                State.ActiveScope!=receipt.ActiveScope||Personal.Storage!=receipt.ProfileScope){
                result.Reason="Operation identity belongs to a different owner context";return result;
            }
            if(!Draft.empty()&&(Draft!=receipt.Payload||Inherit!=receipt.Inherited)){
                result.Reason="Operation identity reused with different value or inheritance intent";return result;
            }
            for(const auto& p:receipt.Payload){
                const auto* d=Catalog.Find(p.first);
                if(!d||!Authorized(*d,State,false)){result.Reason="Operation receipt authority changed";return result;}
            }
            result=receipt.Result;result.Replayed=true;return result;
        }
        if(Personal.Revision!=ObservedRevision){result.Reason="Stale profile or rules revision";return result;}
        if(Draft.empty()){result.Ok=true;return result;}
        struct Group {std::string Owner;Values Next,Prior,PriorEffective;};
        std::vector<Group> groups;
        std::optional<std::pair<Authority,Timing>> boundary;
        Values before;
        for(const auto& key:Catalog.Order()){
            auto v=Draft.find(key);if(v==Draft.end())continue;
            const auto* d=Catalog.Find(key);
            const auto current=Current(key);
            if(!d||!current.Available||!SameValue(current.Requested,Base.at(key))){result.Reason="Changed or unavailable owner value: "+key+" "+current.Reason;return result;}
            if(auto r=Authorized(*d,State,true);!r){result.Reason=key+": "+r.Reason;return result;}
            if(auto r=Catalog.ValidateValue(key,v->second);!r){result.Reason=key+": "+r.Reason;return result;}
            const auto t=std::make_pair(d->Permission,d->Activation);
            if(boundary&&*boundary!=t){result.Reason="Review separate authority or activation-time groups before applying";return result;}
            boundary=t;
            auto i=std::find_if(groups.begin(),groups.end(),[&](const Group& g){return g.Owner==d->Owner;});
            if(i==groups.end()){groups.push_back({d->Owner,{},{},{}});i=std::prev(groups.end());}
            i->Next.emplace(key,v->second);i->Prior.emplace(key,current.Requested);i->PriorEffective.emplace(key,*current.Effective);before.emplace(key,current.Requested);
        }
        // Validate and capture every owner before any write.
        for(const auto& g:groups){auto r=Owners.at(g.Owner).Prepare(g.Next);if(!r){result.Reason=g.Owner+": "+r.Reason;return result;}}
        std::size_t touched=0;
        auto rollback=[&]{
            while(touched){auto& g=groups[--touched];auto& a=Owners.at(g.Owner);
                if(!a.Rollback(g.Prior)){RecoveryNeeded=true;continue;}
                for(const auto& p:g.Prior){const auto* d=Catalog.Find(p.first);auto prior=Requested(*d,&a);
                    const auto effective=a.Read(p.first);
                    if(!prior||!SameValue(*prior,p.second)||!effective||!SameValue(*effective,g.PriorEffective.at(p.first)))RecoveryNeeded=true;
                }
            }
            result.RecoveryRequired=RecoveryNeeded;result.Effective.clear();result.Deferred.clear();result.RestartRequired.clear();
        };
        for(auto& g:groups){
            for(const auto& p:g.Next){const auto* d=Catalog.Find(p.first);if(auto r=Authorized(*d,State,true);!r){result.Reason=r.Reason;rollback();return result;}}
            auto& a=Owners.at(g.Owner);++touched;
            if(auto r=a.Commit(g.Next);!r){result.Reason=g.Owner+": "+r.Reason;rollback();return result;}
            for(const auto& p:g.Next){
                const auto* d=Catalog.Find(p.first);auto actual=a.Read(p.first);
                auto desired=Requested(*d,&a);if(!actual||!desired||!CheckValue(*d,*actual)||!SameValue(*desired,p.second)){
                    result.Reason="Owner readback failed: "+p.first;rollback();return result;
                }
                if(!SameValue(*actual,p.second)){
                    if(d->Activation!=Timing::Restart&&d->Activation!=Timing::Reload){result.Reason="Effective value differs: "+p.first;rollback();return result;}
                    result.Deferred.emplace(p.first,p.second);
                    if(OwnerRestartPending(*d,&a,*actual,*desired))result.RestartRequired.insert(p.first);
                }
                result.Effective.emplace(p.first,*actual);
            }
        }
        // This is a metadata journal; native domain adapters retain authority over active values.
        ++Personal.Revision;result.Revision=Personal.Revision;
        for(const auto& p:Draft){
            const auto* d=Catalog.Find(p.first);
            // The dedicated domain owns device/display/input-device values;
            // avoid copying those into a personal cross-device profile.
            if(d->Classification==Privacy::Ordinary&&d->Storage!=Scope::Display&&d->Storage!=Scope::Device&&d->Storage!=Scope::InputDevice){
                if(Inherit.count(p.first))Personal.Overrides.erase(p.first);
                else Personal.Overrides[p.first]=p.second;
            }
            if(d->Classification==Privacy::Ordinary||d->Classification==Privacy::LocalOnly)RememberFront(Personal.Changed,p.first);
        }
        HistoryEntry history{operation,std::move(source),Personal.Revision,{},{}};
        for(const auto& p:Draft){
            auto* d=Catalog.Find(p.first);if(d->Classification==Privacy::Ordinary||d->Classification==Privacy::LocalOnly){history.Before.emplace(p.first,before.at(p.first));history.After.emplace(p.first,p.second);}
        }
        if(!history.After.empty()){Personal.History.push_back(std::move(history));if(Personal.History.size()>MaxHistory)Personal.History.pop_front();}
        result.Ok=true;Cache(std::move(operation),Draft,result);Discard();return result;
    }
};
}

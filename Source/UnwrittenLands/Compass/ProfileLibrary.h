#pragma once
#include "Presets.h"

namespace Compass::LocalProfiles {
constexpr std::size_t MaxProfiles=64,MaxMetadataBytes=512*1024;
struct Record {
    // LocalPlayer records archive current native preferences; only Profile
    // records may participate in active owner-admission selection.
    Profile Personal;
    // Private local device/display/input-device annotation snapshots. These
    // are never exported or activated merely by loading a profile manifest.
    std::map<Id,Profile> Calibration;
};
struct Difference {
    Id Field;
    std::optional<Value> Left,Right;
    std::string ScopeIdentity;
    bool LeftInherited=false,RightInherited=false;
};
struct CompareResult {
    std::vector<Difference> Fields;
    std::size_t UnknownLeft=0,UnknownRight=0;
    std::vector<Id> DeviceOnlyLeft,DeviceOnlyRight;
};
struct DuplicateOptions {
    bool CopyQuarantine=true;
    // Device binding cannot be inferred from a profile name or index.
    // Copying calibration requires an explicit owner-reviewed scope allowlist.
    std::set<Id> ApprovedCalibrationCopies;
};
struct OwnerBinding {
    std::string OwnerScope,ProfileKey;
    std::uint64_t ProfileRevision=0;
    bool operator==(const OwnerBinding&)const=default;
};
struct Manifest;
class Controller;
class Library {
    const Registry* Catalog=nullptr;
    std::string Owner;
    std::map<Id,Record> Records;
    std::uint64_t Revision=0;
    Id Last,LastOperation;
    friend class Controller;
    friend struct Manifest;
    bool NameAvailable(std::string_view label,std::string_view except={})const{
        if(label.empty()||!BoundedText(label,128))return false;
        const auto normalized=Normalize(label);if(normalized.empty())return false;
        for(const auto& p:Records)if(p.first!=except&&Normalize(p.second.Personal.Label)==normalized)return false;
        return true;
    }
    bool ProfileValues(const Profile& p)const{
        if(!Catalog||!Storage::ProfileKey(p.Key)||p.Overrides.size()>Storage::MaxSettings||p.Unknown.size()>Storage::MaxSettings)return false;
        auto scopeValues=[&](const Values& values,bool quarantine){
            for(const auto& v:values){
                if(!ValidName(v.first)||Storage::PrivateField(Catalog,v.first))return false;
                const auto* d=Catalog->Find(v.first);
                if(!quarantine&&(!d||d->Storage!=p.Storage||!Catalog->ValidateValue(v.first,v.second)))return false;
                if(!Storage::EncodeValue(v.second))return false;
            }
            return true;
        };
        if(!scopeValues(p.Overrides,false)||!scopeValues(p.InheritedBaseline,false)||!scopeValues(p.Unknown,true))return false;
        auto safeIds=[&](const auto& ids){for(const auto& id:ids)if(Storage::PrivateField(Catalog,id))return false;return true;};
        if(!safeIds(p.Locks)||!safeIds(p.Pins)||!safeIds(p.Viewed)||!safeIds(p.Changed))return false;
        for(const auto& group:p.PinGroups)if(!safeIds(group.second))return false;
        for(const auto& history:p.History){
            for(const auto& item:history.Before)if(Storage::PrivateField(Catalog,item.first))return false;
            for(const auto& item:history.After)if(Storage::PrivateField(Catalog,item.first))return false;
        }
        return bool(Storage::EncodeProfile(p,1,Catalog));
    }
    bool ValidRecord(const Record& record)const{
        if((record.Personal.Storage!=Scope::Profile&&record.Personal.Storage!=Scope::LocalPlayer)||record.Personal.Label.empty()||!BoundedText(record.Personal.Label,128)||
            !ProfileValues(record.Personal)||record.Calibration.size()>32)return false;
        for(const auto& c:record.Calibration){
            const auto scope=c.second.Storage;
            if(!Storage::ProfileKey(c.first)||c.first!=c.second.Key||
                (scope!=Scope::Device&&scope!=Scope::Display&&scope!=Scope::InputDevice)||!ProfileValues(c.second))return false;
        }
        return true;
    }
    bool CanRevise()const{return Revision<std::numeric_limits<std::uint64_t>::max();}
    Result RecordSelection(std::string operation,const Id& profile){
        const auto record=Records.find(profile);
        if(record==Records.end()||record->second.Personal.Storage!=Scope::Profile||!CanRevise())return Result::Reject("Selection metadata cannot be written");
        Last=profile;LastOperation=std::move(operation);++Revision;return Result::Success();
    }
public:
    Library(const Registry& registry,std::string ownerScope):Catalog(&registry),Owner(std::move(ownerScope)){}
    bool Ready()const{return Catalog&&Catalog->Ready()&&Storage::ProfileKey(Owner);}
    const std::string& OwnerScope()const{return Owner;}
    std::uint64_t GenerationRevision()const{return Revision;}
    const Id& LastConfirmed()const{return Last;}
    const Id& LastSelectionOperation()const{return LastOperation;}
    const std::map<Id,Record>& All()const{return Records;}
    const Record* Find(const Id& id)const{auto i=Records.find(id);return i==Records.end()?nullptr:&i->second;}
    Result AddExisting(Record record){
        const auto& p=record.Personal;
        if(!Ready()||!CanRevise()||Records.size()>=MaxProfiles||Records.count(p.Key)||!NameAvailable(p.Label)||!ValidRecord(record))
            return Result::Reject("Invalid, oversized, duplicate or nonlocal profile record");
        const auto key=p.Key;Records.emplace(key,std::move(record));++Revision;return Result::Success();
    }
    Result Create(Id key,std::string label,Scope archiveScope=Scope::Profile){
        Record record;record.Personal.Key=std::move(key);record.Personal.Label=std::move(label);record.Personal.Storage=archiveScope;
        return AddExisting(std::move(record));
    }
    Result Rename(const Id& key,std::string label,std::uint64_t expected){
        auto i=Records.find(key);
        if(!CanRevise()||expected!=Revision||i==Records.end()||!NameAvailable(label,key))return Result::Reject("Profile name or library revision changed");
        i->second.Personal.Label=std::move(label);++Revision;return Result::Success();
    }
    Result Duplicate(const Id& source,Id target,std::string label,DuplicateOptions options={}){
        const auto* existing=Find(source);if(!existing)return Result::Reject("Source profile not found");
        Record copy;copy.Personal.Key=std::move(target);copy.Personal.Label=std::move(label);copy.Personal.View=existing->Personal.View;copy.Personal.Storage=existing->Personal.Storage;
        auto copyEligible=[&](const Values& from,Values& to,Scope scope){
            for(const auto& p:from){const auto* d=Catalog->Find(p.first);
                if(d&&d->Storage==scope&&!Storage::PrivateField(Catalog,p.first)&&Catalog->ValidateValue(p.first,p.second))to.emplace(p);}
        };
        copyEligible(existing->Personal.Overrides,copy.Personal.Overrides,copy.Personal.Storage);
        copyEligible(existing->Personal.InheritedBaseline,copy.Personal.InheritedBaseline,copy.Personal.Storage);
        if(options.CopyQuarantine)copy.Personal.Unknown=existing->Personal.Unknown;
        copy.Personal.BasePresets=existing->Personal.BasePresets;
        for(const auto& pin:existing->Personal.Pins){const auto* d=Catalog->Find(pin);if(d&&!Storage::PrivateField(Catalog,pin)&&d->QuickAccess)copy.Personal.Pins.push_back(pin);}
        for(const auto& key:existing->Personal.Locks){const auto* d=Catalog->Find(key);if(d&&d->LockEligible&&!Storage::PrivateField(Catalog,key))copy.Personal.Locks.insert(key);}
        for(const auto& group:existing->Personal.PinGroups){
            std::vector<Id> pins;
            for(const auto& key:group.second){const auto* d=Catalog->Find(key);if(d&&d->QuickAccess&&!Storage::PrivateField(Catalog,key))pins.push_back(key);}
            if(!pins.empty())copy.Personal.PinGroups.emplace(group.first,std::move(pins));
        }
        for(const auto& key:options.ApprovedCalibrationCopies){
            auto i=existing->Calibration.find(key);if(i==existing->Calibration.end())return Result::Reject("Reviewed calibration identity missing");
            Profile p;p.Key=i->second.Key;p.Label=i->second.Label;p.Storage=i->second.Storage;
            copyEligible(i->second.Overrides,p.Overrides,p.Storage);copyEligible(i->second.InheritedBaseline,p.InheritedBaseline,p.Storage);
            if(options.CopyQuarantine)p.Unknown=i->second.Unknown;
            copy.Calibration.emplace(key,std::move(p));
        }
        // History, viewed, recent searches and consent never become another
        // player's history. Source and its unknown/calibrations remain intact.
        return AddExisting(std::move(copy));
    }
    Result UpdateMetadata(Record after,std::uint64_t expectedLibrary,std::uint64_t expectedProfile){
        auto i=Records.find(after.Personal.Key);
        if(!CanRevise()||expectedLibrary!=Revision||i==Records.end()||i->second.Personal.Revision!=expectedProfile||
            after.Personal.Storage!=i->second.Personal.Storage||after.Personal.Revision<expectedProfile||!NameAvailable(after.Personal.Label,after.Personal.Key)||!ValidRecord(after))
            return Result::Reject("Profile identity, permissions, scope or revision changed");
        i->second=std::move(after);++Revision;return Result::Success();
    }
    std::optional<CompareResult> Compare(const Id& left,const Id& right)const{
        const auto* a=Find(left);const auto* b=Find(right);if(!a||!b||a->Personal.Storage!=b->Personal.Storage)return std::nullopt;
        CompareResult out;
        auto scan=[&](const Profile& x,const Profile& y,const Id& key){
            out.UnknownLeft+=x.Unknown.size();out.UnknownRight+=y.Unknown.size();
            for(const auto& row:Catalog->All()){
                const auto& d=row.second;
                if(d.Storage!=x.Storage||Storage::PrivateField(Catalog,d.Id))continue;
                auto desired=[](const Profile& p,const Definition& definition){
                    auto actual=p.Overrides.find(definition.Id);if(actual!=p.Overrides.end())return std::pair<Value,bool>{actual->second,false};
                    auto baseline=p.InheritedBaseline.find(definition.Id);if(baseline!=p.InheritedBaseline.end())return std::pair<Value,bool>{baseline->second,true};
                    return std::pair<Value,bool>{definition.Default,true};
                };
                auto u=desired(x,d),v=desired(y,d);
                if(!SameValue(u.first,v.first)||u.second!=v.second)out.Fields.push_back({d.Id,std::move(u.first),std::move(v.first),key,u.second,v.second});
            }
        };
        scan(a->Personal,b->Personal,{});
        for(const auto& p:a->Calibration){
            auto i=b->Calibration.find(p.first);if(i==b->Calibration.end()||i->second.Storage!=p.second.Storage){
                out.DeviceOnlyLeft.push_back(p.first);out.UnknownLeft+=p.second.Unknown.size();
            }else scan(p.second,i->second,p.first);
        }
        for(const auto& p:b->Calibration){
            auto i=a->Calibration.find(p.first);if(i==a->Calibration.end()||i->second.Storage!=p.second.Storage){
                out.DeviceOnlyRight.push_back(p.first);out.UnknownRight+=p.second.Unknown.size();
            }
        }
        return out;
    }
};

enum class Durability { Committed, Rejected, Unknown };
struct Ticket {
    std::string Operation,OwnerScope;
    Id Target;
    std::uint64_t ExpectedLibraryRevision=0,ExpectedProfileRevision=0;
    OwnerBinding Previous;
    bool operator==(const Ticket&)const=default;
};
struct OwnerAdmission {
    std::function<std::optional<OwnerBinding>()> ReadActive;
    std::function<Result(const OwnerBinding&,const Record&)> Prepare;
    std::function<Result(const Record&)> Select;
    std::function<Result(const OwnerBinding&)> Rollback;
    std::function<Durability(const Library&)> Persist;
};
class Controller {
    Library& Repository;
    OwnerAdmission Owner;
    std::optional<OwnerBinding> Active;
    std::optional<Ticket> Offered;
    bool Recovery=false;
    bool ValidBinding(const OwnerBinding& b)const{
        return b.OwnerScope==Repository.OwnerScope()&&Storage::ProfileKey(b.ProfileKey);
    }
    bool Restore(const OwnerBinding& previous){
        auto rollback=Owner.Rollback(previous);auto actual=Owner.ReadActive();
        if(!rollback||!actual||*actual!=previous){Recovery=true;Active.reset();return false;}
        Active=*actual;return true;
    }
public:
    Controller(Library& manager,OwnerAdmission owner):Repository(manager),Owner(std::move(owner)){}
    const std::optional<OwnerBinding>& Readback()const{return Active;}
    bool NeedsRecovery()const{return Recovery;}
    // Reopening metadata is read-only. It never dispatches a selection.
    Result Reconcile(){
        if(!Repository.Ready()||!Owner.ReadActive)return Result::Reject("Owner readback unavailable");
        auto actual=Owner.ReadActive();
        if(!actual||!ValidBinding(*actual)){Active.reset();return Result::Reject("Owner identity not admitted");}
        const auto* found=Repository.Find(actual->ProfileKey);
        if(!found||found->Personal.Storage!=Scope::Profile||found->Personal.Revision!=actual->ProfileRevision){Active.reset();return Result::Reject("Actual owner profile requires explicit migration or selection");}
        if(Recovery&&Repository.LastConfirmed()!=actual->ProfileKey){Active.reset();return Result::Reject("Durable metadata and actual owner need recovery reconciliation");}
        Active=*actual;Recovery=false;return Result::Success();
    }
    std::optional<Ticket> Preview(const Id& target,std::string operation){
        if(Recovery||!Repository.Ready()||!Owner.ReadActive||operation.empty()||!BoundedText(operation,128))return std::nullopt;
        const auto* record=Repository.Find(target);auto current=Owner.ReadActive();
        if(!record||record->Personal.Storage!=Scope::Profile||!current||!ValidBinding(*current))return std::nullopt;
        Offered=Ticket{std::move(operation),Repository.OwnerScope(),target,Repository.GenerationRevision(),record->Personal.Revision,*current};
        return Offered;
    }
    void Discard(){Offered.reset();}
    Result Select(const Ticket& ticket,bool explicitlyApproved){
        if(!explicitlyApproved)return Result::Reject("Selection preview is not an activation");
        if(Recovery)return Result::Reject("Earlier selection needs recovery");
        if(!Owner.ReadActive||!Owner.Prepare||!Owner.Select||!Owner.Rollback||!Owner.Persist)return Result::Reject("Actual owner selection contract unavailable");
        const auto* selected=Repository.Find(ticket.Target);
        if(!selected||selected->Personal.Storage!=Scope::Profile)return Result::Reject("Local-player archive is not an activatable owner profile");
        if(ticket.Operation==Repository.LastSelectionOperation()&&ticket.Target==Repository.LastConfirmed()){
            auto read=Owner.ReadActive();if(read&&ValidBinding(*read)&&read->ProfileKey==ticket.Target&&read->ProfileRevision==ticket.ExpectedProfileRevision){Active=*read;return Result::Success();}
            Recovery=true;return Result::Reject("Repeated selection receipt no longer matches owner");
        }
        if(!Offered||*Offered!=ticket||ticket.OwnerScope!=Repository.OwnerScope()||ticket.ExpectedLibraryRevision!=Repository.GenerationRevision())
            return Result::Reject("Stale or unknown selection preview");
        const auto* record=Repository.Find(ticket.Target);auto current=Owner.ReadActive();
        if(!record||record->Personal.Revision!=ticket.ExpectedProfileRevision||!current||*current!=ticket.Previous)
            return Result::Reject("Owner or target revision changed");
        auto prepared=Owner.Prepare(*current,*record);if(!prepared)return prepared;
        auto stillCurrent=Owner.ReadActive();if(!stillCurrent||*stillCurrent!=ticket.Previous||ticket.ExpectedLibraryRevision!=Repository.GenerationRevision())
            return Result::Reject("Owner or library changed during preparation");
        const Record target=*record;
        auto applied=Owner.Select(target);
        auto actual=Owner.ReadActive();
        if(ticket.ExpectedLibraryRevision!=Repository.GenerationRevision()){Restore(ticket.Previous);return Result::Reject("Library changed during owner selection");}
        const OwnerBinding wanted{Repository.OwnerScope(),target.Personal.Key,target.Personal.Revision};
        if(!applied||!actual||*actual!=wanted){
            const bool recovered=Restore(ticket.Previous);
            return Result::Reject(recovered?"Owner did not attest selected profile; previous restored":"Profile selection needs recovery");
        }
        auto candidate=Repository;
        if(auto saved=candidate.RecordSelection(ticket.Operation,ticket.Target);!saved){Restore(ticket.Previous);return saved;}
        switch(Owner.Persist(candidate)){
        case Durability::Committed:Repository=std::move(candidate);Active=wanted;Offered.reset();return Result::Success();
        case Durability::Rejected:Restore(ticket.Previous);return Result::Reject("Metadata persistence rejected; previous selection restored or needs recovery");
        case Durability::Unknown:Recovery=true;Active.reset();return Result::Reject("Selection persistence unknown; reconcile durable receipt and owner before retry");
        }
        return Result::Reject("Unknown selection state");
    }
};

struct Manifest {
    static std::optional<std::string> Encode(const Library& library,std::uint64_t generation){
        if(!library.Ready()||generation==0)return std::nullopt;
        std::string body="COMPASS-PROFILES1\nG\t"+std::to_string(generation)+"\nO\t"+Storage::Hex(library.Owner)+"\nR\t"+
            std::to_string(library.Revision)+"\nS\t"+Storage::Hex(library.Last)+"\nT\t"+Storage::Hex(library.LastOperation)+"\n";
        auto nested=[&](char tag,const Profile& p){
            auto blob=Storage::EncodeProfile(p,1,library.Catalog);if(!blob||blob->size()>MaxMetadataBytes/2)return false;
            body+=std::string(1,tag)+"\t"+Storage::Hex(*blob)+"\n";return body.size()<=MaxMetadataBytes;
        };
        for(const auto& entry:library.Records){
            if(!library.ValidRecord(entry.second)||!nested('P',entry.second.Personal))return std::nullopt;
            for(const auto& scope:entry.second.Calibration)if(!nested('C',scope.second))return std::nullopt;
        }
        body+="Z\t"+std::to_string(Storage::Checksum(body))+"\n";
        return body.size()<=MaxMetadataBytes?std::optional<std::string>(std::move(body)):std::nullopt;
    }
    struct Decoded {Library Data;std::uint64_t Generation;};
    static std::optional<Decoded> Decode(const Registry& registry,std::string_view bytes,std::string_view owner){
        if(bytes.size()>MaxMetadataBytes||bytes.size()<20||bytes.back()!='\n')return std::nullopt;
        const auto marker=bytes.rfind("\nZ\t");if(marker==std::string_view::npos)return std::nullopt;
        auto checksum=Storage::Integer<std::uint64_t>(bytes.substr(marker+3,bytes.size()-marker-4));
        if(!checksum||*checksum!=Storage::Checksum(bytes.substr(0,marker+1)))return std::nullopt;
        auto lines=Storage::Split(bytes.substr(0,marker),'\n');
        if(lines.empty()||lines[0]!="COMPASS-PROFILES1")return std::nullopt;
        Library library(registry,std::string(owner));std::set<char> fields;
        std::optional<Record> record;std::uint64_t generation=0,revision=0;Id selected,operation;
        auto flush=[&](){if(!record)return true;auto status=library.AddExisting(std::move(*record));record.reset();return bool(status);};
        for(std::size_t i=1;i<lines.size();++i){
            auto f=Storage::Split(lines[i],'\t');if(f.size()!=2||f[0].size()!=1)return std::nullopt;
            const char tag=f[0][0];
            if(tag=='P'||tag=='C'){
                if(fields!=std::set<char>{'G','O','R','S','T'})return std::nullopt;
                auto blob=Storage::Unhex(f[1]);auto p=blob?Storage::DecodeProfile(*blob,&registry):std::optional<Storage::DecodedProfile>{};
                if(!p||p->Generation!=1)return std::nullopt;
                if(tag=='P'){if(!flush())return std::nullopt;record=Record{std::move(p->Record),{}};}
                else {if(!record||record->Calibration.size()>=32)return std::nullopt;const auto key=p->Record.Key;
                    if(!record->Calibration.emplace(key,std::move(p->Record)).second)return std::nullopt;}
                continue;
            }
            if(record||!fields.insert(tag).second)return std::nullopt;
            if(tag=='G'||tag=='R'){auto n=Storage::Integer<std::uint64_t>(f[1]);if(!n)return std::nullopt;if(tag=='G')generation=*n;else revision=*n;}
            else if(tag=='O'||tag=='S'||tag=='T'){
                auto x=Storage::Unhex(f[1]);if(!x)return std::nullopt;
                if(tag=='O'){if(*x!=owner)return std::nullopt;}
                else if(tag=='S')selected=*x;else operation=*x;
            }else return std::nullopt;
        }
        if(!flush()||fields!=std::set<char>{'G','O','R','S','T'}||generation==0||revision<library.Revision||
           (!selected.empty()&&(!library.Find(selected)||library.Find(selected)->Personal.Storage!=Scope::Profile))||selected.empty()!=operation.empty()||!BoundedText(operation,128))return std::nullopt;
        library.Revision=revision;library.Last=std::move(selected);library.LastOperation=std::move(operation);
        return Decoded{std::move(library),generation};
    }
};
struct Recovery {
    std::optional<Manifest::Decoded> Data;
    unsigned Slot=0;
    bool InvalidSlot=false,Ambiguous=false;
};
inline Recovery Recover(const Storage::Slots& slots,const Registry& registry,std::string_view owner){
    Recovery out;if(!slots.Read)return out;
    for(unsigned k=0;k<2;++k){
        auto bytes=slots.Read(k);if(!bytes)continue;
        auto candidate=Manifest::Decode(registry,*bytes,owner);if(!candidate){out.InvalidSlot=true;continue;}
        if(out.Data&&candidate->Generation==out.Data->Generation){
            auto original=slots.Read(out.Slot);if(!original||*original!=*bytes)out.Ambiguous=true;
        }
        if(!out.Data||candidate->Generation>out.Data->Generation){
            out.Data=std::move(candidate);out.Slot=k;out.Ambiguous=false;
        }
    }
    if(out.Ambiguous)out.Data.reset();
    return out;
}
inline Result Save(const Storage::Slots& slots,const Registry& registry,const Library& library,std::optional<std::uint64_t> expectedGeneration=std::nullopt){
    if(!slots.Read||!slots.WriteDurable)return Result::Reject("Profile library storage unavailable");
    const auto prior=Recover(slots,registry,library.OwnerScope());
    if(prior.Ambiguous||(!prior.Data&&prior.InvalidSlot))return Result::Reject("Corrupted originals preserved for recovery");
    const auto oldGeneration=prior.Data?prior.Data->Generation:0;
    if((expectedGeneration&&*expectedGeneration!=oldGeneration)||oldGeneration==std::numeric_limits<std::uint64_t>::max()||
        (prior.Data&&prior.Data->Data.GenerationRevision()>library.GenerationRevision()))return Result::Reject("Stale profile library generation");
    auto bytes=Manifest::Encode(library,oldGeneration+1);if(!bytes)return Result::Reject("Profile library exceeds bounded storage");
    const auto target=prior.Data?1u-prior.Slot:0u;
    if(!slots.WriteDurable(target,*bytes))return Result::Reject("Write unconfirmed; preserve previous slot");
    const auto actual=slots.Read(target);
    return actual&&*actual==*bytes?Result::Success():Result::Reject("Durable profile readback mismatch");
}
}

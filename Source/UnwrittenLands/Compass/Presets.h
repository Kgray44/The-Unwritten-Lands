#pragma once
#include "Persistence.h"

namespace Compass::Presets {
struct Module {
    Id Key;
    std::string Label,Description;
    Scope Storage=Scope::Profile;
    std::uint64_t Revision=1;
    Values Fields;
};
struct Imported {
    Module Value;
    Values Quarantine;
    std::vector<std::string> Notices;
};
inline Result Validate(const Registry& catalog,const Module& module){
    if(!ValidName(module.Key)||module.Revision==0||module.Label.empty()||!BoundedText(module.Label,128)||!BoundedText(module.Description,512)||
       module.Fields.empty()||module.Fields.size()>1024)return Result::Reject("Invalid preset identity or size");
    for(const auto& p:module.Fields){
        const auto* d=catalog.Find(p.first);
        if(!d||!IsLocalPresetEligible(*d)||d->Storage!=module.Storage||!catalog.ValidateValue(p.first,p.second))
            return Result::Reject("Field not eligible in this preset scope: "+p.first);
    }
    return Result::Success();
}
class Library {
    const Registry& Catalog;
    std::map<Id,std::map<std::uint64_t,Module>> Revisions;
    std::set<Id> Hidden;
public:
    explicit Library(const Registry& c):Catalog(c){}
    const Module* Find(const Id& id,std::uint64_t revision=0)const{
        auto m=Revisions.find(id);if(m==Revisions.end()||m->second.empty())return nullptr;
        if(revision==0){if(Hidden.count(id))return nullptr;return &m->second.rbegin()->second;}
        auto r=m->second.find(revision);return r==m->second.end()?nullptr:&r->second;
    }
    Result Save(Module module){
        if(auto valid=Validate(Catalog,module);!valid)return valid;
        auto found=Revisions.find(module.Key);
        if(found==Revisions.end()){
            if(Revisions.size()>=128||module.Revision!=1)return Result::Reject("New preset must use revision 1 within library limits");
        }else{
            if(found->second.size()>=64||found->second.rbegin()->first==std::numeric_limits<std::uint64_t>::max()||module.Revision!=found->second.rbegin()->first+1)
                return Result::Reject("Preset revision must append to immutable history");
        }
        Hidden.erase(module.Key);const auto id=module.Key;const auto rev=module.Revision;
        Revisions[id].emplace(rev,std::move(module));return Result::Success();
    }
    Result Rename(const Id& id,std::string label){
        const auto* original=Find(id);if(!original)return Result::Reject("Unknown preset");
        auto copy=*original;copy.Label=std::move(label);++copy.Revision;return Save(std::move(copy));
    }
    Result Duplicate(const Id& id,Id newId,std::string label){
        const auto* original=Find(id);if(!original||Revisions.count(newId))return Result::Reject("Unknown source or duplicate identity");
        auto copy=*original;copy.Key=std::move(newId);copy.Label=std::move(label);copy.Revision=1;return Save(std::move(copy));
    }
    // Unlist, don't erase revisions that profiles may still reference.
    Result Remove(const Id& id){if(!Find(id))return Result::Reject("Unknown preset");Hidden.insert(id);return Result::Success();}
    std::vector<Id> All()const{std::vector<Id> ids;for(const auto& p:Revisions)if(!Hidden.count(p.first))ids.push_back(p.first);return ids;}
    std::vector<Module> Snapshot()const{std::vector<Module> out;for(const auto& byId:Revisions)for(const auto& revision:byId.second)out.push_back(revision.second);return out;}
    const std::set<Id>& HiddenKeys()const{return Hidden;}

};
struct Selection {
    std::set<Id> Fields;
    std::set<Id> Categories;
    bool KeepOverrides=true;
};
struct Proposal {
    Id Key;
    Value Before=false,After=false;
    std::vector<Id> Modules;
    bool Selected=false,Protected=false,Conflicted=false,Unavailable=false;
    std::string Reason;
};
struct Comparison {
    std::vector<Proposal> Rows;
    bool Custom=false;
    bool Ready=true;
    const Proposal* Find(const Id& key)const{for(const auto& r:Rows)if(r.Key==key)return &r;return nullptr;}
};
inline Comparison Compare(const Registry& registry,const Session& session,const std::vector<Module>& modules,const Selection& selection,
    const std::map<Id,Value>& explicitlyResolved={}){
    Comparison out;
    std::map<Id,std::vector<std::pair<Id,Value>>> offers;
    for(const auto& m:modules){
        if(!Validate(registry,m)){out.Ready=false;continue;}
        for(const auto& p:m.Fields)offers[p.first].emplace_back(m.Key,p.second);
    }
    for(const auto& p:offers){
        const auto* d=registry.Find(p.first);const auto actual=session.Current(p.first);
        Proposal row;row.Key=p.first;row.Before=actual.Pending.value_or(actual.Requested);row.After=p.second.front().second;
        row.Selected=(selection.Fields.empty()&&selection.Categories.empty())||selection.Fields.count(p.first)||selection.Categories.count(d->Category);
        for(const auto& c:p.second){row.Modules.push_back(c.first);if(!SameValue(c.second,row.After))row.Conflicted=true;}
        if(row.Conflicted){
            auto known=explicitlyResolved.find(p.first);
            if(known!=explicitlyResolved.end()&&registry.ValidateValue(p.first,known->second)&&
                std::any_of(p.second.begin(),p.second.end(),[&](const auto& offer){return SameValue(offer.second,known->second);})){
                row.After=known->second;row.Conflicted=false;
            }else row.Reason="Choose which module should own this conflicting value";
        }
        if(session.Preferences().Locks.count(p.first)||
            (selection.KeepOverrides&&session.Preferences().Overrides.count(p.first)&&!SameValue(row.Before,row.After))){
            row.Protected=true;row.Reason="Protected field or retained explicit override";
        }
        if(!actual.Available){row.Unavailable=true;row.Reason=actual.Reason;}
        if(row.Selected&&!row.Protected&&!row.Unavailable&&row.Conflicted)out.Ready=false;
        if(!row.Selected||row.Protected||row.Unavailable||row.Conflicted)out.Custom=true;
        out.Rows.emplace_back(std::move(row));
    }
    return out;
}
inline Result Stage(Session& session,const Comparison& comparison){
    if(!comparison.Ready)return Result::Reject("Resolve preset conflicts before staging");
    Values changes;
    for(const auto& row:comparison.Rows)if(row.Selected&&!row.Protected&&!row.Unavailable&&!row.Conflicted)changes.emplace(row.Key,row.After);
    return session.EditMany(changes);
}
// Mark applied requested values only after the owner transaction succeeded.
// A preset library revision remains immutable; protected fields retain prior
// metadata. Partial application is Custom, not an implicit subscription.
inline Result Confirm(Profile& profile,const Registry& catalog,const std::vector<Module>& modules,
    const Comparison& comparison,const ApplyResult& apply){
    if(!apply.Ok)return Result::Reject("Cannot record a preset before owner confirmation");
    for(const auto& row:comparison.Rows){
        if(!row.Selected||row.Protected||row.Conflicted||row.Unavailable)continue;
        auto active=apply.Effective.find(row.Key);
        auto deferred=apply.Deferred.find(row.Key);
        if(active==apply.Effective.end()||(deferred==apply.Deferred.end()&&!SameValue(active->second,row.After))||
           (deferred!=apply.Deferred.end()&&!SameValue(deferred->second,row.After)))continue;
        if(!catalog.ValidateValue(row.Key,row.After))continue;
        if(const auto* d=catalog.Find(row.Key);d&&d->Storage==profile.Storage){
            profile.InheritedBaseline[row.Key]=row.After;profile.Overrides.erase(row.Key);
            for(const auto& module:modules)if(std::find(row.Modules.begin(),row.Modules.end(),module.Key)!=row.Modules.end()){
                const auto field=module.Fields.find(row.Key);
                if(field!=module.Fields.end()&&SameValue(field->second,row.After))profile.BasePresets[module.Key]=module.Revision;
            }
        }
    }
    return Result::Success();
}
inline std::optional<std::string> EncodeLocal(const Registry& catalog,const Library& library){
    std::string body="COMPASS-LOCAL-LIBRARY1\n";
    for(const auto& m:library.Snapshot()){
        if(!Validate(catalog,m))return std::nullopt;
        body+="M\t"+Storage::Hex(m.Key)+"\t"+Storage::Hex(m.Label)+"\t"+Storage::Hex(m.Description)+"\t"+
            std::to_string(static_cast<unsigned>(m.Storage))+"\t"+std::to_string(m.Revision)+"\n";
        for(const auto& field:m.Fields){
            auto v=Storage::EncodeValue(field.second);if(!v)return std::nullopt;
            body+="F\t"+Storage::Hex(field.first)+"\t"+*v+"\n";
            if(body.size()>Storage::MaxBytes)return std::nullopt;
        }
    }
    for(const auto& key:library.HiddenKeys())body+="H\t"+Storage::Hex(key)+"\n";
    body+="Z\t"+std::to_string(Storage::Checksum(body))+"\n";
    return body.size()<=Storage::MaxBytes?std::optional<std::string>(std::move(body)):std::nullopt;
}
inline std::optional<Library> DecodeLocal(const Registry& catalog,std::string_view data){
    if(data.size()>Storage::MaxBytes||data.size()<20||data.back()!='\n')return std::nullopt;
    const auto marker=data.rfind("\nZ\t");if(marker==std::string_view::npos)return std::nullopt;
    auto checksum=Storage::Integer<std::uint64_t>(data.substr(marker+3,data.size()-marker-4));
    if(!checksum||*checksum!=Storage::Checksum(data.substr(0,marker+1)))return std::nullopt;
    const auto lines=Storage::Split(data.substr(0,marker),'\n');
    if(lines.empty()||lines[0]!="COMPASS-LOCAL-LIBRARY1")return std::nullopt;
    Library library(catalog);std::optional<Module> module;bool hidden=false;
    auto flush=[&](){if(!module)return true;auto result=library.Save(std::move(*module));module.reset();return bool(result);};
    for(std::size_t i=1;i<lines.size();++i){
        const auto f=Storage::Split(lines[i],'\t');if(f.empty())return std::nullopt;
        if(f[0]=="M"){
            if(hidden||f.size()!=6||!flush())return std::nullopt;
            auto key=Storage::Unhex(f[1]),label=Storage::Unhex(f[2]),description=Storage::Unhex(f[3]);
            auto scope=Storage::Integer<unsigned>(f[4]);auto revision=Storage::Integer<std::uint64_t>(f[5]);
            if(!key||!label||!description||!scope||!revision||*scope>static_cast<unsigned>(Scope::Developer))return std::nullopt;
            module=Module{*key,*label,*description,static_cast<Scope>(*scope),*revision,{}};
        }else if(f[0]=="F"){
            if(hidden||!module||f.size()!=3||module->Fields.size()>=1024)return std::nullopt;
            auto key=Storage::Unhex(f[1]);auto value=Storage::DecodeValue(f[2]);
            if(!key||!value)return std::nullopt;
            auto mapped=catalog.Canonical(*key);if(!mapped||!module->Fields.emplace(*mapped,std::move(*value)).second)return std::nullopt;
        }else if(f[0]=="H"){
            if(f.size()!=2||!flush())return std::nullopt;hidden=true;
            auto key=Storage::Unhex(f[1]);if(!key||!library.Remove(*key))return std::nullopt;
        }else return std::nullopt;
    }
    if(!flush())return std::nullopt;
    return library;
}
inline std::optional<std::string> Export(const Registry& catalog,const Module& module){
    if(!Validate(catalog,module))return std::nullopt;
    std::string data="COMPASS-PRESET1\nK\t"+Storage::Hex(module.Key)+"\nN\t"+Storage::Hex(module.Label)+"\nD\t"+Storage::Hex(module.Description)+
        "\nS\t"+std::to_string(static_cast<unsigned>(module.Storage))+"\nR\t"+std::to_string(module.Revision)+"\n";
    for(const auto& p:module.Fields){
        const auto* definition=catalog.Find(p.first);
        if(!definition||!IsPublicPortable(*definition))return std::nullopt;
        const auto text=Storage::EncodeValue(p.second);if(!text)return std::nullopt;
        data+="F\t"+Storage::Hex(p.first)+"\t"+*text+"\n";
        if(data.size()>128*1024)return std::nullopt;
    }
    data+="Z\t"+std::to_string(Storage::Checksum(data))+"\n";return data;
}
inline std::optional<Imported> Import(const Registry& catalog,std::string_view data){
    if(data.size()>128*1024||data.size()<20||data.back()!='\n')return std::nullopt;
    const auto marker=data.rfind("\nZ\t");if(marker==std::string_view::npos)return std::nullopt;
    const auto checksum=Storage::Integer<std::uint64_t>(data.substr(marker+3,data.size()-marker-4));
    if(!checksum||*checksum!=Storage::Checksum(data.substr(0,marker+1)))return std::nullopt;
    auto lines=Storage::Split(data.substr(0,marker),'\n');if(lines.empty()||lines[0]!="COMPASS-PRESET1")return std::nullopt;
    Imported out;auto& m=out.Value;std::set<char> heads;std::set<Id> keys;Values raw;
    for(std::size_t i=1;i<lines.size();++i){
        const auto f=Storage::Split(lines[i],'\t');if(f.size()<2||f[0].size()!=1)return std::nullopt;
        const char tag=f[0][0];
        if(tag=='F'){
            if(f.size()!=3||raw.size()>=1024)return std::nullopt;
            auto key=Storage::Unhex(f[1]);auto value=Storage::DecodeValue(f[2]);
            if(!key||!ValidName(*key)||!value||!raw.emplace(*key,std::move(*value)).second)return std::nullopt;
        }else{
            if(f.size()!=2||!heads.insert(tag).second)return std::nullopt;
            if(tag=='K'||tag=='N'||tag=='D'){
                auto text=Storage::Unhex(f[1]);if(!text||!BoundedText(*text,tag=='D'?512:128))return std::nullopt;
                if(tag=='K')m.Key=*text;else if(tag=='N')m.Label=*text;else m.Description=*text;
            }else if(tag=='S'){
                auto v=Storage::Integer<unsigned>(f[1]);if(!v||*v>static_cast<unsigned>(Scope::Developer))return std::nullopt;m.Storage=static_cast<Scope>(*v);
            }else if(tag=='R'){auto v=Storage::Integer<std::uint64_t>(f[1]);if(!v||!*v)return std::nullopt;m.Revision=*v;}
            else return std::nullopt;
        }
    }
    if(heads!=std::set<char>{'K','N','D','R','S'}||!ValidName(m.Key)||m.Label.empty())return std::nullopt;
    for(const auto& p:raw){
        auto key=catalog.Canonical(p.first);const auto* d=key?catalog.Find(*key):nullptr;
        if(d&&(d->Classification==Privacy::Consent||d->Classification==Privacy::Secret))return std::nullopt;
        if(!d||!IsPublicPortable(*d)||d->Storage!=m.Storage||!catalog.ValidateValue(*key,p.second)){
            out.Quarantine.emplace(p.first,p.second);out.Notices.emplace_back("Not applied: "+p.first);continue;
        }
        if(!keys.insert(*key).second)return std::nullopt;
        m.Fields.emplace(*key,p.second);
    }
    return out;
}
class Profiles {
    std::map<Id,Profile> Records;
public:
    Result Add(Profile p){
        if(!Storage::ProfileKey(p.Key)||p.Label.empty()||!BoundedText(p.Label,128)||Records.size()>=64||Records.count(p.Key))
            return Result::Reject("Invalid or duplicate profile");
        const auto key=p.Key;Records.emplace(key,std::move(p));return Result::Success();
    }
    Profile* Find(const Id& id){auto i=Records.find(id);return i==Records.end()?nullptr:&i->second;}
    const Profile* Find(const Id& id)const{auto i=Records.find(id);return i==Records.end()?nullptr:&i->second;}
    Result Rename(const Id& id,std::string label){
        auto* p=Find(id);if(!p||label.empty()||!BoundedText(label,128))return Result::Reject("Invalid profile name");
        p->Label=std::move(label);return Result::Success();
    }
    Result Duplicate(const Registry& registry,const Id& from,Id to,std::string label){
        auto* source=Find(from);if(!source||source->Storage!=Scope::Profile)return Result::Reject("Only a local profile can be deliberately duplicated");
        Profile p;p.Key=std::move(to);p.Label=std::move(label);p.View=source->View;
        for(const auto& entry:source->Overrides){
            const auto* d=registry.Find(entry.first);
            if(d&&d->Storage==Scope::Profile&&d->Classification==Privacy::Ordinary)p.Overrides.emplace(entry.first,entry.second);
        }
        for(const auto& v:source->Pins)if(registry.Find(v)&&!Storage::PrivateField(&registry,v))p.Pins.push_back(v);
        for(const auto& v:source->Locks)if(registry.Find(v)&&!Storage::PrivateField(&registry,v))p.Locks.insert(v);
        return Add(std::move(p));
    }
};
}

#pragma once
#include "ProfileLibrary.h"

namespace Compass::PersonalExchange {
// Personal snapshot exchange is intentionally narrower than a preset or a
// LocalPlayer archive. No owner/profile identifier, original archive label,
// history, calibration, locks, private records or world data cross the boundary.
constexpr std::size_t MaxBytes=64*1024,MaxFields=128,MaxInputBytes=MaxBytes+MaxFields+4;
inline bool Eligible(const Definition& d){
    const bool scalar=d.Type==Kind::Boolean||d.Type==Kind::Integer||d.Type==Kind::Number||d.Type==Kind::Enumeration||d.Type==Kind::Range||d.Type==Kind::Color;
    return scalar&&d.Storage==Scope::LocalPlayer&&d.Permission==Authority::Personal&&d.Activation==Timing::Immediate&&
        !d.Experimental&&d.Classification==Privacy::Ordinary&&IsPublicPortable(d);
}
struct Imported {
    Values Fields;
    // Future/unknown IDs are reported in review; raw unknown values are never
    // put in a personal archive or re-exported. No implied default value.
    std::vector<Id> Quarantined;
};
inline std::optional<std::string> Export(const Registry& catalog,const LocalProfiles::Record& snapshot,const std::vector<Id>& selected){
    if(!catalog.Ready()||snapshot.Personal.Storage!=Scope::LocalPlayer||selected.empty()||selected.size()>MaxFields)return std::nullopt;
    std::set<Id> ids;
    for(const auto& id:selected)if(!ids.insert(id).second)return std::nullopt;
    std::string data="COMPASS-PERSONAL1\nS\tLocalPlayer\n";
    for(const auto& id:ids){
        const auto* def=catalog.Find(id);const auto v=snapshot.Personal.Overrides.find(id);
        if(!def||!Eligible(*def)||v==snapshot.Personal.Overrides.end()||!catalog.ValidateValue(id,v->second))return std::nullopt;
        const auto encoded=Storage::EncodeValue(v->second);if(!encoded||encoded->size()>1024)return std::nullopt;
        data+="F\t"+Storage::Hex(id)+"\t"+Storage::Hex(def->StorageUnit)+"\t"+*encoded+"\n";
        if(data.size()>MaxBytes-32)return std::nullopt;
    }
    data+="Z\t"+std::to_string(Storage::Checksum(data))+"\n";return data;
}
inline std::optional<Imported> Import(const Registry& catalog,std::string_view data){
    if(!catalog.Ready()||data.size()>MaxInputBytes||data.size()<30||data.back()!='\n')return std::nullopt;
    // Slate/Windows clipboard can use CRLF. Canonicalize only line endings,
    // never content; reject a bare carriage return instead of rewriting data.
    std::string normalized;
    if(data.find('\r')!=std::string_view::npos){
        normalized.reserve(data.size());for(std::size_t i=0;i<data.size();++i){
            if(data[i]=='\r'){if(i+1>=data.size()||data[i+1]!='\n')return std::nullopt;continue;}
            normalized+=data[i];
        }data=normalized;
    }
    if(data.size()>MaxBytes)return std::nullopt;
    const auto marker=data.rfind("\nZ\t");if(marker==std::string_view::npos)return std::nullopt;
    const auto checksum=Storage::Integer<std::uint64_t>(data.substr(marker+3,data.size()-marker-4));
    if(!checksum||*checksum!=Storage::Checksum(data.substr(0,marker+1)))return std::nullopt;
    const auto lines=Storage::Split(data.substr(0,marker),'\n');
    if(lines.size()<3||lines.size()>MaxFields+2||lines[0]!="COMPASS-PERSONAL1"||lines[1]!="S\tLocalPlayer")return std::nullopt;
    Imported out;std::set<Id> raw,canonical;
    for(std::size_t i=2;i<lines.size();++i){
        const auto f=Storage::Split(lines[i],'\t');if(f.size()!=4||f[0]!="F"||f[3].size()>1024)return std::nullopt;
        const auto id=Storage::Unhex(f[1]),unit=Storage::Unhex(f[2]);
        if(!id||!ValidName(*id)||!raw.insert(*id).second||!unit||!BoundedText(*unit,32)||f[3].empty()||f[3][0]=='k'||f[3][0]=='l')return std::nullopt;
        const auto value=Storage::DecodeValue(f[3]);if(!value)return std::nullopt;
        const auto key=catalog.Canonical(*id);const auto* def=key?catalog.Find(*key):nullptr;
        if(!def){out.Quarantined.push_back(*id);continue;}
        // Reject known non-personal or invalid values, even if the rest of the
        // manifest is benign. Unknown future entries are never executed.
        if(!Eligible(*def)||!canonical.insert(*key).second||*unit!=def->StorageUnit||!catalog.ValidateValue(*key,*value))return std::nullopt;
        out.Fields.emplace(*key,*value);
    }
    return out;
}
inline std::optional<LocalProfiles::Record> ArchiveCopy(const Registry& catalog,const Imported& imported,
    Id freshKey,std::string label,const std::vector<Id>& selected){
    if(!Storage::ProfileKey(freshKey)||label.empty()||!BoundedText(label,128)||selected.empty()||selected.size()>MaxFields)return std::nullopt;
    LocalProfiles::Record result;auto& p=result.Personal;p.Key=std::move(freshKey);p.Label=std::move(label);p.Storage=Scope::LocalPlayer;
    for(const auto& id:selected){
        const auto* def=catalog.Find(id);const auto value=imported.Fields.find(id);
        if(!def||!Eligible(*def)||value==imported.Fields.end()||!catalog.ValidateValue(id,value->second)||!p.Overrides.emplace(id,value->second).second)return std::nullopt;
    }
    return result;
}
}

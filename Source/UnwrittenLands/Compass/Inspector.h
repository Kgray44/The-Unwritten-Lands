#pragma once
#include "Settings.h"
#include <cctype>
namespace Compass::Inspection {
struct Entry {
    Id Key;std::string Owner,Category,Localization,StorageUnit,RequiredCapability,Source,Reason;
    Scope Storage=Scope::Profile;Authority Permission=Authority::Personal;Timing Activation=Timing::Immediate;
    std::uint32_t Schema=0;
    std::optional<Value> Requested,Effective,Pending;
    std::vector<Id> Dependencies,Conflicts,MigrationAliases;
    bool Available=false,Restricted=false,RestartPending=false,Inherited=false,Locked=false,Modified=false,ReadbackKnown=false,MetadataOnly=false,IncompleteHelp=false,MissingLocalization=false;
};
struct View {bool Authorized=false,RecoveryRequired=false;std::uint64_t Revision=0;std::size_t Matching=0,Pending=0;std::vector<Entry> Rows;};
inline std::string Lower(std::string_view s){std::string out;out.reserve(s.size());for(unsigned char c:s)out.push_back(static_cast<char>(std::tolower(c)));return out;}
// Explicit Developer page permission; no writes, no editor spawning, no
// diagnostic dump. Do not even query native values for private settings.
// Select/bound the displayed fields before calling owner Read callbacks.
inline View Inspect(const Registry& registry,const Session& session,std::string_view query,bool developerPage,std::size_t limit=120,std::size_t offset=0){
    View out;
    if(!developerPage||!session.CurrentContext().Developer||query.size()>160||limit<1||limit>256)return out;
    out.Authorized=true;out.Revision=session.Preferences().Revision;out.RecoveryRequired=session.NeedsRecovery();out.Pending=session.Pending().size();
    const auto q=Lower(query);
    for(const auto& pair:registry.All()){
        const auto& d=pair.second;
        if(d.Classification==Privacy::Secret||d.Classification==Privacy::Consent)continue;
        if(!q.empty()&&Lower(d.Id+" "+d.Owner+" "+d.Category+" "+d.Label).find(q)==std::string::npos)continue;
        if(out.Matching++<offset||out.Rows.size()>=limit)continue;
        Entry row;row.Key=d.Id;row.Owner=d.Owner;row.Category=d.Category;row.Localization=d.LocalizationKey;row.StorageUnit=d.StorageUnit;row.RequiredCapability=d.RequiredCapability;
        row.Storage=d.Storage;row.Permission=d.Permission;row.Activation=d.Activation;row.Schema=d.Version;
        row.IncompleteHelp=d.Description.empty()||d.Increase.empty()||d.Decrease.empty()||d.Recommendation.empty()||d.Cost.empty();row.MissingLocalization=d.LocalizationKey.empty();
        auto publicKey=[&](const Id& key){const auto* dep=registry.Find(key);return dep&&dep->Classification==Privacy::Ordinary;};
        for(const auto& dep:d.Dependencies)if(publicKey(dep.Setting))row.Dependencies.push_back(dep.Setting);
        for(const auto& dep:d.Conflicts)if(publicKey(dep.Setting))row.Conflicts.push_back(dep.Setting);
        row.MigrationAliases=d.MigrationAliases;
        if(d.Classification!=Privacy::Ordinary){row.MetadataOnly=true;row.Reason="Private local value hidden from developer inspection.";}
        else{
            const auto state=session.Current(d.Id);
            row.Requested=state.Requested;row.Effective=state.Effective;row.Pending=state.Pending;row.Source=state.Source;row.Reason=state.Reason;
            row.Available=state.Available;row.Restricted=state.Restricted;row.RestartPending=state.RestartPending;row.Inherited=state.Inherited;row.Locked=state.Locked;row.Modified=state.Modified;row.ReadbackKnown=state.Effective.has_value();
        }
        out.Rows.push_back(std::move(row));
    }
    return out;
}
}

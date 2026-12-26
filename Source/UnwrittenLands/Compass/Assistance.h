#pragma once
#include "Registry.h"

namespace Compass::Assistance {
struct Category {
    std::string Id;
    std::vector<std::string> Modes; // Ordered more assistance to more self-direction.
    std::string Default;
};
struct Choice {
    std::string Requested;
    std::optional<std::string> Effective;
    std::string Reason;
};
inline bool Valid(const Category& c){
    return ValidName(c.Id)&&c.Modes.size()>=2&&c.Modes.size()<=8&&
        std::find(c.Modes.begin(),c.Modes.end(),c.Default)!=c.Modes.end()&&
        std::set<std::string>(c.Modes.begin(),c.Modes.end()).size()==c.Modes.size()&&
        std::all_of(c.Modes.begin(),c.Modes.end(),[](const auto& x){return !x.empty()&&BoundedText(x,64);});
}
// One preference per category; no hidden global difficulty writer.
using Profile=std::map<Id,std::string>;
inline Result Set(const Category& c,Profile& p,std::string value){
    if(!Valid(c)||std::find(c.Modes.begin(),c.Modes.end(),value)==c.Modes.end())return Result::Reject("Unsupported assistance mode");
    p[c.Id]=std::move(value);return Result::Success();
}
inline Choice Resolve(const Category& category,const Profile& p,const std::set<std::string>& allowed,
    std::optional<std::string> temporary=std::nullopt){
    Choice out;auto i=p.find(category.Id);out.Requested=temporary.value_or(i==p.end()?category.Default:i->second);
    if(!Valid(category)){out.Reason="Activity contract not available";return out;}
    auto desired=std::find(category.Modes.begin(),category.Modes.end(),out.Requested);
    if(desired==category.Modes.end()){out.Reason="Saved mode requires review";desired=std::find(category.Modes.begin(),category.Modes.end(),category.Default);}
    if(allowed.count(*desired)){out.Effective=*desired;return out;}
    for(auto cursor=desired;cursor!=category.Modes.end();++cursor)if(allowed.count(*cursor)){
        out.Effective=*cursor;out.Reason="Stored request restricted; using permitted more hands-on mode";return out;}
    out.Reason="No compatible supported activity mode; preserve the request";return out;
}
inline Result MigrateUnset(const std::vector<Category>& domains,Profile& p,std::size_t legacyLevel){
    for(const auto& domain:domains)if(!Valid(domain))return Result::Reject("Invalid activity contract");
    for(const auto& domain:domains)if(!p.count(domain.Id))p.emplace(domain.Id,domain.Modes[std::min(legacyLevel,domain.Modes.size()-1)]);
    return Result::Success();
}
}

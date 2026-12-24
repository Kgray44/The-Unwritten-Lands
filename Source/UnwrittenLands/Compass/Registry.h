#pragma once
#include <algorithm>
#include "Units.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace Compass {
using Id = std::string;
struct Binding {
    std::string Device, Context, Primary, Secondary;
    bool operator==(const Binding& b) const { return Device==b.Device&&Context==b.Context&&Primary==b.Primary&&Secondary==b.Secondary; }
};
struct Bounds {
    double Lower=0, Upper=0;
    bool operator==(const Bounds& b) const { return Lower==b.Lower&&Upper==b.Upper; }
};
struct Color {
    std::array<double,4> Channels{0,0,0,1};
    bool operator==(const Color& b) const { return Channels==b.Channels; }
};
using TextList=std::vector<std::string>;
using Value=std::variant<bool,std::int64_t,double,std::string,Binding,Bounds,Color,TextList>;
using Values=std::map<Id,Value>;
enum class Scope { Installation, Device, Display, LocalPlayer, Profile, InputDevice, Character, World, SharedWorld, Server, Session, Experiment, Preview, Developer };
enum class Depth { Simple, Advanced, Expert };
enum class Kind { Boolean, Integer, Number, Enumeration, Text, Binding, Range, Color, OrderedList };
enum class Timing { Immediate, ConfirmedPreview, SafeTick, Reload, Restart, CreationOnly, Migration };
enum class Authority { Personal, WorldAdmin, ServerAdmin, Developer };
enum class Privacy { Ordinary, LocalOnly, Consent, Secret };
struct Range {
    double Minimum=0, Maximum=0, Step=1;
    unsigned Precision=0;
};
struct Dependency {
    Id Setting;
    std::optional<Value> Equals;
};
struct Result {
    bool Ok=false;
    std::string Reason;
    explicit operator bool() const {return Ok;}
    static Result Success(){return {true,{}};}
    static Result Reject(std::string s){return {false,std::move(s)};}
};
struct Definition {
    std::string Id;
    std::string Owner, Category, Subcategory, Label, Description;
    std::string Increase, Decrease, Recommendation, Cost, Example, Failure, Diagram;
    std::string Unit, StorageUnit, RequiredCapability, ApplyEffect;
    std::string LocalizationKey;
    Kind Type=Kind::Boolean;
    Scope Storage=Scope::Profile;
    Depth Visibility=Depth::Simple;
    Timing Activation=Timing::Immediate;
    Authority Permission=Authority::Personal;
    Privacy Classification=Privacy::Ordinary;
    std::uint32_t Version=1;
    Value Default=false;
    std::optional<Value> Realistic;
    std::optional<Value> Recommended;
    std::optional<Range> Limits;
    std::vector<std::string> Choices, Aliases, MigrationAliases, Related;
    std::vector<Dependency> Dependencies, Conflicts;
    bool Experimental=false, Portable=true, PresetEligible=true, LockEligible=true, Previewable=false;
    bool QuickAccess=true;
};

inline bool IsWorld(Scope s){return s==Scope::World||s==Scope::SharedWorld||s==Scope::Experiment;}
inline bool IsLocalPresetEligible(const Definition& d) {
    return d.PresetEligible && (d.Classification==Privacy::Ordinary||d.Classification==Privacy::LocalOnly) &&
        d.Storage!=Scope::Session && d.Storage!=Scope::Preview &&
        d.Storage!=Scope::Developer && d.Storage!=Scope::Server && d.Storage!=Scope::Character;
}
inline bool IsPublicPortable(const Definition& d) {
    return d.Portable && d.Classification==Privacy::Ordinary && IsLocalPresetEligible(d) &&
        d.Storage!=Scope::Display && d.Storage!=Scope::InputDevice && d.Storage!=Scope::Installation;
}
inline bool ValidName(std::string_view id) {
    if(id.empty()||id.size()>160||id.find('.')==std::string_view::npos||id.front()=='.'||id.back()=='.')return false;
    bool lastDot=false;
    for(char c:id){
        if(c=='.'){if(lastDot)return false;lastDot=true;}
        else {lastDot=false;if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;}
    }
    return true;
}
inline bool BoundedText(std::string_view s,std::size_t maximum=1024) {
    if(s.size()>maximum)return false;
    for(unsigned char c:s)if(c<32||c==127)return false;
    return true;
}
inline bool InRange(double n,const Range& r) {
    if(!std::isfinite(n)||n<r.Minimum||n>r.Maximum)return false;
    return true;
}
inline Result CheckValue(const Definition& d,const Value& value) {
    switch(d.Type) {
    case Kind::Boolean: if(!std::holds_alternative<bool>(value))return Result::Reject("Expected Boolean"); break;
    case Kind::Integer: {
        const auto* v=std::get_if<std::int64_t>(&value);
        if(!v||!d.Limits||!InRange(double(*v),*d.Limits))return Result::Reject("Integer outside supported range");
        break;
    }
    case Kind::Number: {
        const auto* v=std::get_if<double>(&value);
        if(!v||!d.Limits||!InRange(*v,*d.Limits))return Result::Reject("Number outside supported range");
        break;
    }
    case Kind::Enumeration: {
        const auto* v=std::get_if<std::string>(&value);
        if(!v||std::find(d.Choices.begin(),d.Choices.end(),*v)==d.Choices.end())return Result::Reject("Unknown choice");
        break;
    }
    case Kind::Text: {
        const auto* v=std::get_if<std::string>(&value);
        if(!v||!BoundedText(*v))return Result::Reject("Invalid text");
        break;
    }
    case Kind::Binding: {
        const auto* v=std::get_if<Binding>(&value);
        if(!v||v->Device.empty()||v->Context.empty()||!BoundedText(v->Device,64)||!BoundedText(v->Context,128)||
           !BoundedText(v->Primary,128)||!BoundedText(v->Secondary,128)||(!v->Primary.empty()&&v->Primary==v->Secondary))
            return Result::Reject("Invalid binding");
        break;
    }
    case Kind::Range: {
        const auto* v=std::get_if<Bounds>(&value);
        if(!v||!d.Limits||!InRange(v->Lower,*d.Limits)||!InRange(v->Upper,*d.Limits)||v->Lower>v->Upper)return Result::Reject("Invalid bounds");
        break;
    }
    case Kind::Color: {
        const auto* v=std::get_if<Color>(&value);
        if(!v)return Result::Reject("Expected color");
        for(double c:v->Channels)if(!std::isfinite(c)||c<0||c>1)return Result::Reject("Color outside linear unit range");
        break;
    }
    case Kind::OrderedList: {
        const auto* v=std::get_if<TextList>(&value);
        if(!v||v->size()>128)return Result::Reject("Invalid ordered list");
        std::set<std::string> seen;
        for(const auto& s:*v)if(s.empty()||!BoundedText(s,128)||!seen.insert(s).second)return Result::Reject("Invalid list member");
        break;
    }
    }
    return Result::Success();
}
inline std::string Normalize(std::string_view s) {
    std::string out;out.reserve(s.size());
    for(unsigned char c:s){
        if(c>='A'&&c<='Z')c=static_cast<unsigned char>(c-'A'+'a');
        if((c>='a'&&c<='z')||(c>='0'&&c<='9')||c>=128)out+=char(c);
        else if(!out.empty()&&out.back()!=' ')out+=' ';
    }
    if(!out.empty()&&out.back()==' ')out.pop_back();
    return out;
}
inline std::vector<std::string> Words(std::string_view q,std::size_t limit=16) {
    std::vector<std::string> words;
    const auto s=Normalize(q);
    for(std::size_t i=0;i<s.size()&&words.size()<limit;){
        auto p=s.find(' ',i);if(p==std::string::npos)p=s.size();
        words.emplace_back(s.substr(i,p-i));i=p+1;
    }
    return words;
}
struct SearchHit {
    Id Setting;
    int Score=0;
    std::string Reason;
    bool BeyondView=false;
};

class Registry {
    std::map<Id,Definition> Definitions;
    std::map<Id,Id> Renames;
    struct IndexEntry{Id Setting;std::string Label,Aliases,Extra;};
    std::vector<IndexEntry> Index;
    std::map<std::string,std::vector<std::size_t>> Tokens;
    std::vector<Id> Ordered;
    bool Sealed=false;
    bool Visit(const Id& id,std::set<Id>& active,std::set<Id>& done,std::vector<Id>& result)const {
        if(done.count(id))return true;
        if(!active.insert(id).second)return false;
        for(const auto& dep:Definitions.at(id).Dependencies)if(!Visit(dep.Setting,active,done,result))return false;
        active.erase(id);done.insert(id);result.push_back(id);return true;
    }
public:
    Result Add(Definition d) {
        if(Sealed)return Result::Reject("Registry already sealed");
        if(!ValidName(d.Id)||d.Owner.empty()||d.Category.empty()||d.Label.empty()||d.Description.empty()||
            d.Increase.empty()||d.Decrease.empty()||d.Recommendation.empty()||d.Cost.empty()||d.Version==0)
            return Result::Reject("Incomplete identity, ownership or contextual help: "+d.Id);
        if(Definitions.count(d.Id))return Result::Reject("Duplicate setting: "+d.Id);
        if(!BoundedText(d.Owner,128)||!BoundedText(d.Category,128)||!BoundedText(d.Label,256)||
            d.Aliases.size()>128||d.MigrationAliases.size()>32||d.Related.size()>64||d.Dependencies.size()>64||d.Conflicts.size()>64)
            return Result::Reject("Oversized definition metadata");
        for(const auto& alias:d.Aliases)if(alias.empty()||!BoundedText(alias,256))return Result::Reject("Invalid search alias");
        if(d.LocalizationKey.empty())d.LocalizationKey="Compass."+d.Id;
        if(d.Classification==Privacy::Consent||d.Classification==Privacy::Secret){
            if(d.Portable||d.PresetEligible||d.LockEligible||d.Previewable||d.Storage==Scope::World||d.Storage==Scope::SharedWorld||d.Storage==Scope::Server)
                return Result::Reject("Private permissions must stay personal and explicit");
        }
        if(IsWorld(d.Storage)&&d.Permission!=Authority::WorldAdmin)return Result::Reject("Shared world setting needs world authority");
        if(d.Storage==Scope::Server&&d.Permission!=Authority::ServerAdmin)return Result::Reject("Server setting needs server authority");
        if(d.Storage==Scope::Developer&&d.Permission!=Authority::Developer)return Result::Reject("Developer setting needs developer authority");
        if(d.Experimental&&(!IsWorld(d.Storage)||d.Permission!=Authority::WorldAdmin))
            return Result::Reject("Experimental physical law needs world authority");
        if(d.Previewable&&d.Activation!=Timing::Immediate&&d.Activation!=Timing::ConfirmedPreview)
            return Result::Reject("Unsafe preview timing");
        if(d.Limits){
            const auto& r=*d.Limits;
            if(!std::isfinite(r.Minimum)||!std::isfinite(r.Maximum)||!std::isfinite(r.Step)||r.Minimum>=r.Maximum||r.Step<=0.||
                r.Step>r.Maximum-r.Minimum||r.Precision>9)
                return Result::Reject("Invalid range");
        }
        const bool Numeric=d.Type==Kind::Integer||d.Type==Kind::Number||d.Type==Kind::Range;
        if(Numeric&&!d.Limits)return Result::Reject("Missing bounds");
        if(d.Type==Kind::Integer&&d.Limits&&(std::floor(d.Limits->Minimum)!=d.Limits->Minimum||
            std::floor(d.Limits->Maximum)!=d.Limits->Maximum||std::floor(d.Limits->Step)!=d.Limits->Step))
            return Result::Reject("Integer controls need integral bounds and step");
        if(d.Type==Kind::Enumeration){
            std::set<std::string> seen;
            if(d.Choices.empty()||d.Choices.size()>128)return Result::Reject("Empty/oversized enumeration");
            for(const auto& c:d.Choices)if(c.empty()||!BoundedText(c,96)||!seen.insert(c).second)return Result::Reject("Duplicate/invalid enum choice");
        }
        if((!d.Unit.empty()&&d.StorageUnit.empty())||(!d.StorageUnit.empty()&&d.Unit.empty()))
            return Result::Reject("Specify both display and canonical units");
        if(!d.StorageUnit.empty()&&!Units::Compatible(d.StorageUnit,d.Unit))
            return Result::Reject("Unknown or incompatible unit conversion");
        if(auto r=CheckValue(d,d.Default);!r)return Result::Reject(d.Id+": "+r.Reason);
        if(d.Realistic){if(auto r=CheckValue(d,*d.Realistic);!r)return Result::Reject("Invalid realistic baseline");}
        if(d.Recommended){if(auto r=CheckValue(d,*d.Recommended);!r)return Result::Reject("Invalid recommendation");}
        const auto key=d.Id;Definitions.emplace(key,std::move(d));return Result::Success();
    }
    Result Seal() {
        if(Sealed)return Result::Success();
        std::map<Id,Id> renames;
        for(const auto& p:Definitions){
            const auto& d=p.second;
            for(const auto& old:d.MigrationAliases)
                if(!ValidName(old)||Definitions.count(old)||!renames.emplace(old,d.Id).second)
                    return Result::Reject("Duplicate or invalid migration alias: "+old);
            for(const auto& dep:d.Dependencies){
                auto i=Definitions.find(dep.Setting);
                if(i==Definitions.end())return Result::Reject("Missing dependency: "+dep.Setting);
                if(dep.Equals&&!CheckValue(i->second,*dep.Equals))return Result::Reject("Invalid dependency condition");
            }
            for(const auto& dep:d.Conflicts){
                auto i=Definitions.find(dep.Setting);
                if(i==Definitions.end()||dep.Setting==p.first)return Result::Reject("Invalid conflict: "+dep.Setting);
                if(dep.Equals&&!CheckValue(i->second,*dep.Equals))return Result::Reject("Invalid conflict condition");
            }
            for(const auto& k:d.Related)if(!Definitions.count(k))return Result::Reject("Missing related key: "+k);
        }
        std::vector<Id> order;std::set<Id> active,done;
        for(const auto& p:Definitions)if(!Visit(p.first,active,done,order))return Result::Reject("Dependency cycle: "+p.first);
        Index.clear();Tokens.clear();Index.reserve(Definitions.size());
        for(const auto& p:Definitions){
            const auto& d=p.second;std::string aliases;
            for(const auto& alias:d.Aliases){aliases+=" ";aliases+=alias;}
            Index.push_back({p.first,Normalize(d.Label),Normalize(aliases),Normalize(d.Id+" "+d.Description+" "+d.Category+" "+d.Subcategory+" "+d.Owner+" "+d.Unit+" "+d.StorageUnit+" "+d.Example)});
            const auto& e=Index.back();const auto tokens=Words(e.Label+" "+e.Aliases+" "+e.Extra,512);
            std::set<std::string> unique(tokens.begin(),tokens.end());
            for(const auto& token:unique)Tokens[token].push_back(Index.size()-1);
        }
        Renames=std::move(renames);Ordered=std::move(order);Sealed=true;
        return Result::Success();
    }
    bool Ready()const{return Sealed;}
    const Definition* Find(std::string_view id)const {
        const auto i=Definitions.find(std::string(id));return i==Definitions.end()?nullptr:&i->second;
    }
    const std::map<Id,Definition>& All()const{return Definitions;}
    const std::vector<Id>& Order()const{return Ordered;}
    std::optional<Id> Canonical(std::string_view id)const {
        if(Find(id))return std::string(id);
        auto i=Renames.find(std::string(id));if(i!=Renames.end())return i->second;
        return std::nullopt;
    }
    Result ValidateValue(std::string_view id,const Value& v)const{
        const auto* d=Find(id);return d?CheckValue(*d,v):Result::Reject("Unknown setting");
    }
    std::vector<SearchHit> Search(std::string_view query,Depth view=Depth::Simple,std::size_t limit=40)const {
        if(!Sealed||query.size()>256||limit==0)return {};
        const auto q=Normalize(query);auto words=Words(q);if(words.empty())return {};
        // Semantic stop words keep ordinary queries such as "how do I increase
        // performance" and "the forest is too dark" useful without scanning
        // and re-normalizing every definition on each keystroke.
        const std::set<std::string> ignore={"a","an","the","do","i","how","to","is","it","my","of","for","in","too","looks","at","on","when","can","make","increase","decrease","instead"};
        words.erase(std::remove_if(words.begin(),words.end(),[&](const auto& w){return ignore.count(w)>0;}),words.end());
        if(words.empty())return {};
        std::set<std::size_t> candidates;
        for(const auto& word:words){
            auto token=Tokens.lower_bound(word);
            // Candidate selection comes from the immutable index; partial
            // prefix entry works while typing. Cap expansion on noisy input.
            std::size_t expansions=0;
            while(token!=Tokens.end()&&token->first.rfind(word,0)==0&&expansions++<256){
                candidates.insert(token->second.begin(),token->second.end());++token;
            }
        }
        std::vector<SearchHit> hits;
        for(const auto index:candidates){const auto& e=Index[index];
            int score=0;std::string reason;std::size_t matched=0;
            for(const auto& word:words){
                if(e.Label.find(word)!=std::string::npos){score+=12;reason="Name";++matched;}
                else if(e.Aliases.find(word)!=std::string::npos){score+=9;if(reason.empty())reason="Related term or symptom";++matched;}
                else if(e.Extra.find(word)!=std::string::npos){score+=4;if(reason.empty())reason="Description or system";++matched;}
            }
            if(matched==0||matched*2<words.size())continue;
            if(matched==words.size())score+=20;
            else reason+=" (partial match)";
            if(e.Label==q)score+=40;else if(e.Label.find(q)!=std::string::npos)score+=15;
            if(e.Aliases.find(q)!=std::string::npos)score+=18;
            const auto& d=Definitions.at(e.Setting);
            hits.push_back({e.Setting,score,std::move(reason),static_cast<int>(d.Visibility)>static_cast<int>(view)});
        }
        std::stable_sort(hits.begin(),hits.end(),[](const SearchHit& a,const SearchHit& b){return a.Score!=b.Score?a.Score>b.Score:a.Setting<b.Setting;});
        if(hits.size()>limit)hits.resize(limit);
        return hits;
    }
};
}

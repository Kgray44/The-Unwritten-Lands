#pragma once
#include "Settings.h"
#include <charconv>
#include <string_view>

namespace Compass::Storage {
constexpr std::size_t MaxBytes=512*1024, MaxSettings=4096;
inline std::string Hex(std::string_view v) {
    constexpr char digits[]="0123456789abcdef";std::string out;out.reserve(v.size()*2);
    for(unsigned char c:v){out+=digits[c>>4];out+=digits[c&15];}
    return out;
}
inline std::optional<std::string> Unhex(std::string_view v){
    if(v.size()%2||v.size()>MaxBytes)return std::nullopt;
    auto digit=[](char c)->int{return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;};
    std::string out;out.reserve(v.size()/2);
    for(std::size_t i=0;i<v.size();i+=2){int a=digit(v[i]),b=digit(v[i+1]);if(a<0||b<0)return std::nullopt;out+=static_cast<char>(16*a+b);}
    return out;
}
inline std::vector<std::string_view> Split(std::string_view s,char delimiter){
    std::vector<std::string_view> out;
    std::size_t i=0;
    for(;;){auto j=s.find(delimiter,i);if(j==std::string_view::npos){out.emplace_back(s.substr(i));break;}
        out.emplace_back(s.substr(i,j-i));i=j+1;if(out.size()>MaxSettings*4)return {};}
    return out;
}
template<class T> inline std::optional<T> Integer(std::string_view s){
    T out{};if(s.empty()||s.size()>32)return std::nullopt;
    const auto r=std::from_chars(s.data(),s.data()+s.size(),out);
    if(r.ec!=std::errc()||r.ptr!=s.data()+s.size())return std::nullopt;
    return out;
}
inline std::string Real(double value){
    if(!std::isfinite(value))return {};
    char buffer[64];
    const auto r=std::to_chars(buffer,buffer+sizeof(buffer),value,std::chars_format::general,std::numeric_limits<double>::max_digits10);
    return r.ec==std::errc()?std::string(buffer,r.ptr):std::string{};
}
inline std::optional<std::string> EncodeValue(const Value& value){
    if(auto v=std::get_if<bool>(&value))return *v?"b:1":"b:0";
    if(auto v=std::get_if<std::int64_t>(&value))return "i:"+std::to_string(*v);
    if(auto v=std::get_if<double>(&value)){auto text=Real(*v);if(text.empty())return std::nullopt;return "n:"+text;}
    if(auto v=std::get_if<std::string>(&value)){if(!BoundedText(*v))return std::nullopt;return "s:"+Hex(*v);}
    if(auto v=std::get_if<Binding>(&value)){
        for(const auto* x:{&v->Device,&v->Context,&v->Primary,&v->Secondary})if(!BoundedText(*x,128))return std::nullopt;
        return "k:"+Hex(v->Device)+","+Hex(v->Context)+","+Hex(v->Primary)+","+Hex(v->Secondary);
    }
    if(auto v=std::get_if<Bounds>(&value)){
        auto a=Real(v->Lower),b=Real(v->Upper);if(a.empty()||b.empty()||v->Lower>v->Upper)return std::nullopt;
        return "r:"+a+","+b;
    }
    if(auto v=std::get_if<Color>(&value)){
        std::string out="c:";
        for(double n:v->Channels){if(!std::isfinite(n)||n<0||n>1)return std::nullopt;if(out.size()>2)out+=",";out+=Real(n);}
        return out;
    }
    if(auto v=std::get_if<TextList>(&value)){
        if(v->size()>128)return std::nullopt;
        std::string out="l:"+std::to_string(v->size());
        for(const auto& row:*v){if(!BoundedText(row,128)||row.empty())return std::nullopt;out+=","+Hex(row);}
        return out;
    }
    return std::nullopt;
}
inline std::optional<Value> DecodeValue(std::string_view value){
    if(value.size()<2||value[1]!=':'||value.size()>32768)return std::nullopt;
    const auto s=value.substr(2);
    switch(value[0]){
    case 'b':if(s=="1")return Value(true);if(s=="0")return Value(false);return std::nullopt;
    case 'i':if(auto v=Integer<std::int64_t>(s))return Value(*v);return std::nullopt;
    case 'n':if(auto v=Units::Decimal(s))return Value(*v);return std::nullopt;
    case 's':if(auto a=Unhex(s);a&&BoundedText(*a))return Value(*a);return std::nullopt;
    case 'k':{
        auto f=Split(s,',');if(f.size()!=4)return std::nullopt;
        std::array<std::string,4> p;
        for(std::size_t i=0;i<4;++i){auto v=Unhex(f[i]);if(!v||!BoundedText(*v,128))return std::nullopt;p[i]=std::move(*v);}
        return Value(Binding{p[0],p[1],p[2],p[3]});
    }
    case 'r':{
        auto f=Split(s,',');if(f.size()!=2)return std::nullopt;
        auto a=Units::Decimal(f[0]),b=Units::Decimal(f[1]);if(!a||!b||*a>*b)return std::nullopt;return Value(Bounds{*a,*b});
    }
    case 'c':{
        auto f=Split(s,',');if(f.size()!=4)return std::nullopt;
        Color c;for(std::size_t i=0;i<4;++i){auto n=Units::Decimal(f[i]);if(!n||*n<0||*n>1)return std::nullopt;c.Channels[i]=*n;}return Value(c);
    }
    case 'l':{
        auto f=Split(s,',');if(f.empty())return std::nullopt;
        auto n=Integer<unsigned>(f[0]);if(!n||*n>128||f.size()!=std::size_t(*n)+1)return std::nullopt;
        TextList out;for(std::size_t i=1;i<f.size();++i){auto v=Unhex(f[i]);if(!v||v->empty()||!BoundedText(*v,128))return std::nullopt;out.emplace_back(std::move(*v));}return Value(out);
    }
    default:return std::nullopt;
    }
}
inline std::uint64_t Checksum(std::string_view bytes){
    // Corruption/torn-write detection only. Not a signature or permission proof.
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned char c:bytes){hash^=c;hash*=1099511628211ull;}
    return hash;
}
inline bool ProfileKey(std::string_view id){
    if(id.empty()||id.size()>96)return false;
    for(char c:id)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
inline bool PrivateField(const Registry* catalog,const Id& id){
    if(!catalog)return false;
    const auto* d=catalog->Find(id);return d&&(d->Classification==Privacy::Consent||d->Classification==Privacy::Secret);
}
inline std::optional<std::string> EncodeProfile(const Profile& p,std::uint64_t generation,const Registry* catalog=nullptr){
    if(!ProfileKey(p.Key)||!BoundedText(p.Label,128)||generation==0||p.Schema!=1||p.Overrides.size()+p.Unknown.size()+p.InheritedBaseline.size()>MaxSettings||
       p.Pins.size()>128||p.Viewed.size()>64||p.Changed.size()>64||p.SearchHistory.size()>32||p.PinGroups.size()>64||p.History.size()>64||p.BasePresets.size()>128)
        return std::nullopt;
    std::string body="COMPASS1\nG\t"+std::to_string(generation)+"\nK\t"+Hex(p.Key)+"\nN\t"+Hex(p.Label)+"\nS\t"+std::to_string(static_cast<unsigned>(p.Storage))+
        "\nR\t"+std::to_string(p.Revision)+"\nD\t"+std::to_string(static_cast<unsigned>(p.View))+"\n";
    auto values=[&](char tag,const Values& list){
        for(const auto& v:list){
            if(PrivateField(catalog,v.first))continue;
            auto text=EncodeValue(v.second);if(!ValidName(v.first)||!text)return false;
            body+=std::string(1,tag)+"\t"+Hex(v.first)+"\t"+*text+"\n";
            if(body.size()>MaxBytes)return false;
        }
        return true;
    };
    if(!values('O',p.Overrides)||!values('U',p.Unknown)||!values('B',p.InheritedBaseline))return std::nullopt;
    for(const auto& m:p.BasePresets){if(!ValidName(m.first))return std::nullopt;body+="P\t"+Hex(m.first)+"\t"+std::to_string(m.second)+"\n";}
    for(const auto& k:p.Locks){if(!ValidName(k))return std::nullopt;if(!PrivateField(catalog,k))body+="L\t"+Hex(k)+"\n";}
    auto list=[&](char tag,const auto& items,std::size_t limit){
        for(const auto& x:items){if(!BoundedText(x,limit))return false;body+=std::string(1,tag)+"\t"+Hex(x)+"\n";}
        return true;
    };
    if(!list('I',p.Pins,160)||!list('V',p.Viewed,160)||!list('C',p.Changed,160)||!list('Q',p.SearchHistory,256))return std::nullopt;
    for(const auto& group:p.PinGroups){
        if(!BoundedText(group.first,128)||group.second.size()>128)return std::nullopt;
        auto value=EncodeValue(Value(group.second));if(!value)return std::nullopt;
        body+="F\t"+Hex(group.first)+"\t"+*value+"\n";
    }
    for(const auto& entry:p.History){
        if(!BoundedText(entry.Operation,128)||!BoundedText(entry.Source,128)||entry.Before.size()!=entry.After.size()||entry.Before.size()>MaxSettings)return std::nullopt;
        body+="H\t"+Hex(entry.Operation)+"\t"+Hex(entry.Source)+"\t"+std::to_string(entry.Revision)+"\n";
        for(const auto& after:entry.After){
            if(PrivateField(catalog,after.first))continue;
            auto prior=entry.Before.find(after.first);if(prior==entry.Before.end()||!ValidName(after.first))return std::nullopt;
            auto beforeValue=EncodeValue(prior->second),afterValue=EncodeValue(after.second);
            if(!beforeValue||!afterValue)return std::nullopt;
            body+="X\t"+Hex(after.first)+"\t"+*beforeValue+"\t"+*afterValue+"\n";
        }
    }
    body+="Z\t"+std::to_string(Checksum(body))+"\n";
    if(body.size()>MaxBytes)return std::nullopt;
    return body;
}
struct DecodedProfile {
    Profile Record;
    std::uint64_t Generation=0;
    std::vector<std::string> Notices;
};
inline std::optional<DecodedProfile> DecodeProfile(std::string_view text,const Registry* catalog=nullptr,
    std::string_view expectedKey={},std::optional<Scope> expectedScope=std::nullopt){
    if(text.size()>MaxBytes||text.size()<20||text.back()!='\n')return std::nullopt;
    const auto marker=text.rfind("\nZ\t");if(marker==std::string_view::npos)return std::nullopt;
    auto check=Integer<std::uint64_t>(text.substr(marker+3,text.size()-marker-4));
    if(!check||*check!=Checksum(text.substr(0,marker+1)))return std::nullopt;
    auto lines=Split(text.substr(0,marker),'\n');if(lines.empty()||lines[0]!="COMPASS1")return std::nullopt;
    DecodedProfile out;auto& p=out.Record;std::set<char> heads;
    std::set<std::string> rawValues;
    bool history=false;std::size_t total=0;
    auto append=[&](std::vector<std::string>& list,std::string v,std::size_t limit){if(list.size()>=limit||std::find(list.begin(),list.end(),v)!=list.end())return false;list.emplace_back(std::move(v));return true;};
    for(std::size_t n=1;n<lines.size();++n){
        auto f=Split(lines[n],'\t');if(f.size()<2||f[0].size()!=1)return std::nullopt;
        const char tag=f[0][0];if(tag!='H'&&tag!='X'&&history)return std::nullopt;
        if(tag=='G'||tag=='K'||tag=='N'||tag=='S'||tag=='R'||tag=='D'){
            if(f.size()!=2||!heads.insert(tag).second)return std::nullopt;
            if(tag=='K'||tag=='N'){
                auto s=Unhex(f[1]);if(!s)return std::nullopt;
                if(tag=='K'){if(!ProfileKey(*s))return std::nullopt;p.Key=std::move(*s);}
                else {if(!BoundedText(*s,128))return std::nullopt;p.Label=std::move(*s);}
            }else {
                auto value=Integer<std::uint64_t>(f[1]);if(!value)return std::nullopt;
                if(tag=='G'){if(*value==0)return std::nullopt;out.Generation=*value;}
                else if(tag=='R')p.Revision=*value;
                else if(tag=='S'){if(*value>static_cast<unsigned>(Scope::Developer))return std::nullopt;p.Storage=static_cast<Scope>(*value);}
                else {if(*value>2)return std::nullopt;p.View=static_cast<Depth>(*value);}
            }
            continue;
        }
        if(tag=='O'||tag=='U'||tag=='B'){
            if(f.size()!=3||++total>MaxSettings)return std::nullopt;
            auto id=Unhex(f[1]);auto value=DecodeValue(f[2]);if(!id||!value||!ValidName(*id)||!rawValues.insert(std::string(1,tag)+*id).second)return std::nullopt;
            auto* dest=tag=='O'?&p.Overrides:tag=='B'?&p.InheritedBaseline:&p.Unknown;
            if(catalog&&tag!='U'){
                auto mapped=catalog->Canonical(*id);
                if(!mapped||!catalog->ValidateValue(*mapped,*value)){
                    out.Notices.emplace_back("Quarantined unsupported or obsolete setting "+*id);dest=&p.Unknown;
                }else{
                    if(PrivateField(catalog,*mapped)){out.Notices.emplace_back("Private permission excluded");continue;}
                    if(*mapped!=*id)out.Notices.emplace_back("Migrated "+*id+" to "+*mapped);
                    id=std::move(mapped);
                }
            }
            if(!dest->emplace(*id,std::move(*value)).second)return std::nullopt;
            continue;
        }
        if(tag=='P'||tag=='F'){
            if(f.size()!=3)return std::nullopt;
            auto x=Unhex(f[1]);if(!x||!BoundedText(*x,128))return std::nullopt;
            if(tag=='P'){
                auto rev=Integer<std::uint64_t>(f[2]);if(!rev||!ValidName(*x)||p.BasePresets.size()>=128||!p.BasePresets.emplace(*x,*rev).second)return std::nullopt;
            }else{
                auto v=DecodeValue(f[2]);if(!v||!std::holds_alternative<TextList>(*v)||p.PinGroups.size()>=64||!p.PinGroups.emplace(*x,std::get<TextList>(*v)).second)return std::nullopt;
            }
            continue;
        }
        if(tag=='H'){
            history=true;if(f.size()!=4||p.History.size()>=64)return std::nullopt;
            auto op=Unhex(f[1]),source=Unhex(f[2]);auto rev=Integer<std::uint64_t>(f[3]);
            if(!op||!source||!rev||!BoundedText(*op,128)||!BoundedText(*source,128)||*rev>p.Revision||(!p.History.empty()&&*rev<=p.History.back().Revision))return std::nullopt;
            p.History.push_back({*op,*source,*rev,{},{}});continue;
        }
        if(tag=='X'){
            if(p.History.empty()||f.size()!=4||p.History.back().After.size()>=MaxSettings)return std::nullopt;
            auto id=Unhex(f[1]);auto a=DecodeValue(f[2]),b=DecodeValue(f[3]);
            if(!id||!ValidName(*id)||!a||!b)return std::nullopt;
            if(PrivateField(catalog,*id))continue;
            auto& h=p.History.back();if(!h.Before.emplace(*id,std::move(*a)).second||!h.After.emplace(*id,std::move(*b)).second)return std::nullopt;continue;
        }
        if(f.size()!=2)return std::nullopt;
        auto x=Unhex(f[1]);if(!x||!BoundedText(*x,tag=='Q'?256:160))return std::nullopt;
        if(tag=='L'){if(p.Locks.size()>=MaxSettings||!ValidName(*x)||!p.Locks.insert(*x).second)return std::nullopt;}
        else if(tag=='I'){if(!append(p.Pins,*x,128))return std::nullopt;}
        else if(tag=='V'){if(!append(p.Viewed,*x,64))return std::nullopt;}
        else if(tag=='C'){if(!append(p.Changed,*x,64))return std::nullopt;}
        else if(tag=='Q'){if(!append(p.SearchHistory,*x,32))return std::nullopt;}
        else return std::nullopt;
    }
    if(heads!=std::set<char>{'G','K','N','S','R','D'}||(!expectedKey.empty()&&p.Key!=expectedKey)||(expectedScope&&p.Storage!=*expectedScope))return std::nullopt;
    return out;
}
struct Slots {
    // A platform owner provides bounded local reads and durable writes.
    // Writes must never touch the other slot. The previous complete slot
    // remains recoverable after interruption.
    std::function<std::optional<std::string>(unsigned)> Read;
    std::function<bool(unsigned,std::string_view)> WriteDurable;
};
struct Recovery {
    std::optional<DecodedProfile> Data;
    unsigned Slot=0;
    bool InvalidSlot=false,Ambiguous=false;
};
inline Recovery Recover(const Slots& store,const Registry* registry,std::string_view key,Scope scope){
    Recovery r;
    if(!store.Read)return r;
    for(unsigned k=0;k<2;++k){
        auto blob=store.Read(k);if(!blob)continue;
        auto candidate=DecodeProfile(*blob,registry,key,scope);
        if(!candidate){r.InvalidSlot=true;continue;}
        if(r.Data&&candidate->Generation==r.Data->Generation){
            const auto other=store.Read(r.Slot);
            if(!other||*other!=*blob)r.Ambiguous=true;
        }
        if(!r.Data||candidate->Generation>r.Data->Generation){r.Data=std::move(candidate);r.Slot=k;r.Ambiguous=false;}
    }
    if(r.Ambiguous)r.Data.reset();
    return r;
}
inline Result Save(const Slots& store,const Registry* catalog,const Profile& profile,std::optional<std::uint64_t> expectedGeneration=std::nullopt){
    if(!store.Read||!store.WriteDurable)return Result::Reject("Storage adapter unavailable");
    const auto previous=Recover(store,catalog,profile.Key,profile.Storage);
    if(previous.Ambiguous||(!previous.Data&&previous.InvalidSlot))return Result::Reject("Invalid originals preserved; recover profile before saving");
    const auto oldGeneration=previous.Data?previous.Data->Generation:0;
    if(expectedGeneration&&*expectedGeneration!=oldGeneration)return Result::Reject("Stale storage generation");
    if(previous.Data&&previous.Data->Record.Revision>profile.Revision)return Result::Reject("Stored profile revision is newer");
    if(previous.Data&&previous.Data->Generation==std::numeric_limits<std::uint64_t>::max())return Result::Reject("Storage generation exhausted");
    auto generation=previous.Data?previous.Data->Generation+1:1;
    auto blob=EncodeProfile(profile,generation,catalog);if(!blob)return Result::Reject("Profile exceeds format limits");
    const auto slot=previous.Data?1u-previous.Slot:0u;
    if(!store.WriteDurable(slot,*blob))return Result::Reject("Write not confirmed; recover prior or complete newer revision");
    auto actual=store.Read(slot);if(!actual||*actual!=*blob)return Result::Reject("Durable readback failed");
    return Result::Success();
}
}

#pragma once
#include <array>
#include <sstream>
#include <string>
#include <cstdint>

namespace Aether {
struct RuleSet {
    std::string profile="natural";
    int peak=0, complexity=0;
    bool weather=false,links=false,assistance=false,alteration=false;
    std::uint64_t revision=1,tick=0;
    static constexpr std::array<const char*,6> names{"natural","whispers","awakening","arcane","mythic","custom"};
    bool operator==(const RuleSet&)const=default;
    std::string command()const{
        std::ostringstream out;
        out<<"rules "<<profile<<" "<<tick<<" "<<peak<<" "<<complexity<<" "<<weather<<" "
           <<links<<" "<<assistance<<" "<<alteration;
        return out.str();
    }
    bool batch(const std::string& text){
        if(!text.starts_with("rules "))return false;
        RuleSet next=*this;
        std::istringstream in(text.substr(6));
        std::string name;
        int watts,budget,w,l,a,p;
        if(!(in>>name>>next.tick>>watts>>budget>>w>>l>>a>>p)||!next.choose(name)||next.tick<tick)return false;
        if(name=="custom"&&(!next.edit("peak",watts)||!next.edit("complexity",budget)||
            !next.edit("weather",w)||!next.edit("links",l)||!next.edit("assist",a)||!next.edit("alter",p)))return false;
        if(next.command()!=text)return false;
        *this=next;return true;
    }
    bool choose(const std::string& name){
        for(unsigned i=0;i<names.size();++i)if(name==names[i]){
            profile=name;
            peak=std::array{0,5,15,30,60,10}[i];
            complexity=std::array{0,24,96,120,144,96}[i];
            weather=links=assistance=alteration=i>=2;
            return true;
        }
        return false;
    }
    bool edit(const std::string& key,int value){
        if(profile!="custom")return false;
        if(key=="peak"&&value>=1&&value<=60)peak=value;
        else if(key=="complexity"&&value>=1&&value<=144)complexity=value;
        else if(value!=0&&value!=1)return false;
        else if(key=="links")links=value;
        else if(key=="weather")weather=value;
        else if(key=="assist")assistance=value;
        else if(key=="alter")alteration=value;
        else return false;
        return true;
    }
};
}

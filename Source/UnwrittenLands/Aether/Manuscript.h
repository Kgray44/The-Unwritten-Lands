#pragma once
#include "Field.h"
#include "Rules.h"
#include <sstream>
#include <vector>

namespace Aether {
struct LightPlan {
    std::string name="Light";
    int revision=1,watts=5,seconds=60;
    bool valid(int peak)const{
        return Pattern{name}.valid()&&watts>=1&&watts<=peak&&seconds>=1&&seconds<=600&&watts*seconds<=600;
    }
    int request()const{return watts*seconds;}
};
struct Edition {
    LightPlan light;
    Pattern wind;
    std::string note;
};
struct Manuscript {
    LightPlan light;
    std::string note;
    std::vector<Edition> copies;
    int bookmark=-1;
    // Public pattern data only. Leave custody, location, private annotation
    // and local edition identity out of a gift.
    std::string share(const Pattern& p)const{
        std::ostringstream out;
        out<<"leaf1 "<<light.name<<" "<<light.watts<<" "<<light.seconds<<" "
           <<p.name<<" "<<p.radius<<" "<<p.duration<<" "<<p.spin;
        return out.str();
    }
    std::string page(const Pattern& p,int charge)const{
        std::ostringstream out;
        out<<light.name<<" v"<<light.revision<<" | "<<light.watts<<" W for up to "<<light.seconds
            <<" s | transfer "<<std::min({charge,light.request(),300})<<" J (socket limit 300 J)\n"
            <<p.name<<" v"<<p.revision<<" | "<<p.radius<<" m in "<<p.duration<<" s | "
            <<(p.spin==1?"clockwise":"counterclockwise")<<" | "<<p.front(2)<<" m at 2 s, "<<10*p.duration<<" J\n"
            <<"Copies "<<copies.size()<<" | bookmark "<<bookmark+1<<" | "<<note;
        return out.str();
    }
    bool edit(const std::string& command,Pattern& wind,const RuleSet& rules){
        std::istringstream in(command);
        std::string verb,extra;in>>verb;
        if(verb=="learn"){
            if(copies.size()>=16||command.size()>96)return false;
            std::string version;
            Manuscript draft;
            Pattern air;
            if(!(in>>version>>draft.light.name>>draft.light.watts>>draft.light.seconds
                 >>air.name>>air.radius>>air.duration>>air.spin)||in>>extra||
               !draft.light.valid(rules.peak)||!air.valid()||air.radius*air.duration>rules.complexity||
               command!="learn "+draft.share(air))return false;
            copies.push_back({draft.light,air,{}});
            return true;
        }
        if(verb=="inscribe"){
            LightPlan p;
            if(!(in>>p.name>>p.watts>>p.seconds)||in>>extra||!p.valid(rules.peak))return false;
            p.revision=light.revision+1;light=p;return true;
        }
        if(verb=="note"){
            if(!command.starts_with("note ")||command.size()<=5||command.size()>85)return false;
            for(unsigned char byte:command)if(byte<32||byte>126)return false;
            note=command.substr(5);return true;
        }
        if(verb=="duplicate"||verb=="pin"){
            if(in>>extra||copies.size()>=16)return false;
            copies.push_back({light,wind,note});
            if(verb=="pin")bookmark=int(copies.size())-1;
            return true;
        }
        if(verb=="recall"||verb=="favorite"){
            int index=bookmark+1;
            if(verb=="recall"&&!(in>>index))return false;
            if(in>>extra||index<=0||index>int(copies.size()))return false;
            const auto& saved=copies[index-1];
            if(!saved.light.valid(rules.peak)||!saved.wind.valid()||
               saved.wind.radius*saved.wind.duration>rules.complexity)return false;
            const int nextLight=light.revision+1,nextWind=wind.revision+1;
            light=saved.light;wind=saved.wind;note=saved.note;
            light.revision=nextLight;wind.revision=nextWind;return true;
        }
        return false;
    }
};
}

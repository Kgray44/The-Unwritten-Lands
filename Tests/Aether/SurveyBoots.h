#pragma once
#include "Course.h"

// Terminal observer only. Leave Waymark pawn ownership and earlier
// survey journal formats alone. Preserve footing after the first arch.
struct SurveyBoots {
    using Point=Aether::Afterrain::Mark;
    static std::string wrap(Point feet,const std::string& data){
        std::string row="FEET1 "+std::to_string(feet.x)+" "+std::to_string(feet.y)+" "+std::to_string(feet.z);
        std::uint32_t check=2166136261u;
        for(unsigned char b:row+data)check=(check^b)*16777619u;
        return row+" "+std::to_string(check)+"\n"+data;
    }
    static bool split(std::string& bytes,Point& feet){
        feet={};
        if(!bytes.starts_with("FEET1 "))return true;
        auto n=bytes.find('\n');
        if(n>96)return false;
        std::istringstream row(bytes.substr(6,n-6));
        if(!(row>>feet.x>>feet.y>>feet.z)||!feet.valid()||feet.x%100||feet.y%100)return false;
        auto body=bytes.substr(n+1);
        if(wrap(feet,body)!=bytes)return false;
        bytes=std::move(body);
        return true;
    }
    static bool valid(Point feet,const Course& coast,const Aether::Reach& r){
        const auto p=r.shore.crystal;
        auto hit=coast.ground({p.x+feet.x,p.y+feet.y,p.z});
        return hit.valid&&!hit.wet&&hit.height==p.z+feet.z;
    }
};

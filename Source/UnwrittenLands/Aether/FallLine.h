#pragma once
#include "Afterrain.h"
#include "../Hydrology/RunOfRiver.h"

namespace Aether {
// Observations in cm relative to the brass. No water or energy lives in
// this notebook. Both visits must resolve the same owner-issued span.
struct FallLine {
    using Point=Afterrain::Mark;
    struct Site {
        Id world=0,terrain=0,socket=0;
        Confluence::Stroke span;
        Point lip,tail;
        bool valid()const{
            if(!world||!terrain||!socket||!span.valid()||span.dropMm<1000||
               !lip.valid()||!tail.valid()||lip.distance({})>350)return false;
            const double run=lip.distance(tail);
            return run>=350&&std::hypot(run,double(lip.z-tail.z))<=1202&&
                std::abs((lip.z-tail.z)*10-span.dropMm)<=12;
        }
        bool matches(const Site& b)const{
            return valid()&&b.valid()&&world==b.world&&terrain==b.terrain&&socket==b.socket&&
                lip==b.lip&&tail==b.tail&&span.inlet==b.span.inlet&&span.tail==b.span.tail&&
                span.dropMm==b.span.dropMm&&span.millilitres==b.span.millilitres;
        }
        std::string note(bool lower,Point feet)const{
            std::ostringstream out;
            out<<"race1 "<<lower<<" "<<terrain<<" "<<span.inlet<<" "<<span.tail<<" "<<span.millilitres<<" "<<span.dropMm;
            for(auto p:{lip,tail,feet})out<<" "<<p.x<<" "<<p.y<<" "<<p.z;
            return out.str();
        }
    };
    Site site;
    Point upperBank,lowerBank;
    Id first=0,second=0,proof=0;
    double stored=0,loss=0;
    bool observe(const Site& seen,bool lower,Point feet,Id serial){
        const auto point=lower?seen.tail:seen.lip;
        if(!seen.valid()||!feet.valid()||!serial||second||lower!=bool(first)||
           feet.distance(point)>225||std::abs(feet.z-point.z)>150)return false;
        if(!lower){
            site=seen;upperBank=feet;first=serial;
        }else{
            if(!site.matches(seen)||serial<=first||feet.distance(upperBank)<300)return false;
            lowerBank=feet;second=serial;
        }
        return true;
    }
    bool accepts(const Confluence::Stroke& s)const{
        const auto& p=site.span;
        return second&&!proof&&s.valid()&&p.inlet==s.inlet&&p.tail==s.tail&&
            p.millilitres==s.millilitres&&p.dropMm==s.dropMm;
    }
    std::string page()const{
        if(!first)return "From dry ground, sight the lip within 2.25 m. Follow the same water downhill.";
        const auto& p=site.span;
        std::ostringstream out;
        out<<"Mill notebook · reach "<<p.inlet<<" to "<<p.tail<<"\nLip "<<site.lip.x<<","<<site.lip.y
            <<" cm from brass · tail "<<site.tail.x<<","<<site.tail.y<<" cm\n";
        if(!second)return out.str()+"Follow the bank. Sight the tail from a different dry stance.";
        out<<p.dropMm<<" mm fall · "<<p.millilitres<<" mL · "<<p.grossJ()<<" J gross · 34 J shaft\n";
        if(!proof)return out.str()+"Return to the brass. Inspect, sketch, fit wheel and prove wheel.";
        out<<"Return #"<<proof<<" · "<<p.millilitres<<" mL downstream · "<<stored<<" J to cell\n"
           <<p.grossJ()-34.<<" J hydraulic loss · "<<loss<<" J generator loss. Lay pair for lamp or try bell.";
        return out.str();
    }
};
}

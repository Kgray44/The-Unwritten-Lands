#pragma once
#include "Custody.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>

namespace Aether {
// Centimetres relative to the fixed brass fitting. Optical marks confer no
// collision, movement, terrain editing, inventory or ownership rights.
struct Afterrain {
    struct Mark {
        int x=0,y=0,z=0;
        bool operator==(const Mark&)const=default;
        bool valid()const{
            return std::abs(double(z))<=900&&std::hypot(double(x),double(y))<=2400;
        }
        double distance(Mark b)const{return std::hypot(double(x)-b.x,double(y)-b.y);}
    };
    std::array<Mark,8> points{};
    int count=0;
    Id socketBinding=0;
    int guideJ=0;
    bool held()const{return socketBinding!=0;}
    bool fits(Mark p)const{
        if(held()||!p.valid()||count<0||count>=int(points.size()))return false;
        const auto last=count?points[count-1]:Mark{};
        const double run=p.distance(last);
        if(run<150||run>400||p.distance({})<150||std::abs(p.z-last.z)>.45*run)return false;
        for(int i=0;i<count;++i)if(p.distance(points[i])<150)return false;
        return true;
    }
    // Owner samples both feet of the corridor and its centre every
    // 25 cm or less. Fail closed at unknown water, ledge or missing ground.
    template<class Sample>
    static bool traverse(Mark from,Mark to,Sample sample){
        const double run=from.distance(to);
        if(!from.valid()||!to.valid()||run<1||run>400)return false;
        const int steps=int(std::ceil(run/25.));
        const double dx=(to.x-from.x)/run,dy=(to.y-from.y)/run;
        int previous=from.z;
        for(int i=0;i<=steps;++i){
            const double t=double(i)/steps;
            const double x=from.x+(to.x-from.x)*t,y=from.y+(to.y-from.y)*t;
            auto centre=sample(int(std::round(x)),int(std::round(y)));
            if(!centre.valid||centre.wet||std::abs(double(centre.height)-previous)>12||
               (!i&&std::abs(double(centre.height)-from.z)>2)||
               (i==steps&&std::abs(double(centre.height)-to.z)>2))return false;
            for(int off:{-20,20}){
                auto foot=sample(int(std::round(x-dy*off)),int(std::round(y+dx*off)));
                if(!foot.valid||foot.wet||std::abs(double(foot.height)-centre.height)>10)return false;
            }
            previous=centre.height;
        }
        return true;
    }
    int lit()const{return count&&held()?count-1-(guideJ/2)%count:-1;}
    const char* form(int i)const{
        const int rise=points[i].z-(i?points[i-1].z:0);
        return rise>25?"fern":rise< -25?"harebell":"water star";
    }
    std::string leaf(bool shining)const{
        std::ostringstream out;
        out<<"Afterrain   /   "<<count<<" of 8 petals\n";
        for(int i=0;i<count;++i){
            const auto p=points[i];
            out<<(shining&&i==lit()?"✦ ":"· ")<<i+1<<"   "<<form(i)<<"   "<<p.x*.01<<" m E, "<<p.y*.01<<" m N, "
               <<p.z*.01<<" m relative\n";
        }
        if(count)out<<"Rise over 25 cm · fern     fall over 25 cm · harebell     gentle · water star\n";
        if(!held())out<<(count<3?"Mark three dry places, 1.5–4 m apart. Start at the brass.":
            "Bind Light and open path at the lantern. Keep 100 mL in the header.");
        else out<<"Lens holds 100 mL in header · "<<guideJ<<" J to guide. Pour path for roots or close path to release.";
        return out.str();
    }
};
}

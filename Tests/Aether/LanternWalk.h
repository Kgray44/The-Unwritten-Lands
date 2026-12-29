#pragma once
#include "Course.h"
#include <tuple>

// Temporary observer on the generated surface. Never publish simulated pawn
// positions into Waymarks. Only paid marks and the fixture survive re-entry.
struct LanternWalk {
    using Mark=Aether::Afterrain::Mark;
    const Course& coast;
    Aether::Reach& r;
    Mark& feet;
    Aether::SurveyPoint ground(int x,int y)const{
        const auto& lamp=r.shore.crystal;
        auto hit=coast.ground({lamp.x+x,lamp.y+y,lamp.z});
        hit.height-=lamp.z;
        return hit;
    }
    bool step(Mark a,Mark b)const{
        return Aether::Afterrain::traverse(a,b,[&](int x,int y){return ground(x,y);});
    }
    bool intact()const{
        Mark from{};
        for(int i=0;i<r.model.path.count;++i){
            auto b=r.model.path.points[i];
            if(!step(from,b))return false;
            from=b;
        }
        return true;
    }
    std::string chart()const{
        const auto& route=r.model.path;
        const auto& bird=r.model.bird;
        int bx=0,by=0;
        if(bird.flying()){
            int local;
            const int leg=bird.index(route,local);
            const auto a=leg<0?Mark{}:route.points[leg];
            const auto& lamp=r.shore.lamp;
            const auto& origin=r.shore.crystal;
            const auto b=leg<0?Mark{lamp.x-origin.x,lamp.y-origin.y,0}:leg?route.points[leg-1]:Mark{};
            const double fraction=(local+.001*r.millis)/bird.leg(route,leg);
            bx=100*int(std::round((a.x+(b.x-a.x)*fraction)/100.));
            by=100*int(std::round((a.y+(b.y-a.y)*fraction)/100.));
        }
        std::ostringstream out;
        out<<"          N   /   one metre per place\n";
        for(int j=5;j>=-5;--j){
            for(int i=-7;i<=7;++i){
                const int x=feet.x+100*i,y=feet.y+100*j;
                const auto hit=ground(x,y);
                char ch=!hit.valid?'?':hit.wet?'~':hit.height>feet.z+45?'^':hit.height<feet.z-45?'v':'.';
                if(!x&&!y)ch='L';
                for(int k=0;k<route.count;++k)if(x==route.points[k].x&&y==route.points[k].y)
                    ch=r.model.guiding()&&route.lit()==k?'*':char('1'+k);
                const auto& pool=r.model.pool;
                if(pool.owner&&x==pool.site.bank.x&&y==pool.site.bank.y)ch='P';
                if(!i&&!j)ch='@';
                if(bird.flying()&&x==bx&&y==by)ch=bird.paired?'W':'V';
                out<<' '<<ch;
            }
            out<<'\n';
        }
        out<<"@ you   L lens   * guiding petal   ~ water   ^ higher   v lower\n"
           <<feet.x/100<<" m east, "<<feet.y/100<<" m north of lens · height "<<feet.z<<" cm relative\n";
        if(bird.flying())out<<(bird.paired?"W twins":"V swallow")<<" · "<<bx/100<<" m E, "<<by/100<<" m N of brass\n";
        for(auto [name,dx,dy]:std::array<std::tuple<const char*,int,int>,4>{{
            {"north",0,100},{"east",100,0},{"south",0,-100},{"west",-100,0}}}){
            int x=feet.x+dx,y=feet.y+dy;
            const auto p=ground(x,y);
            out<<name<<" "<<(step(feet,{x,y,p.height})?std::to_string(p.height-feet.z)+" cm":"blocked")<<"   ";
        }
        if(r.model.pool.owner)out<<"\nP sounding bank\n"<<r.skyPage();
        return out.str();
    }
    Aether::Result move(const std::string& c){
        if(c=="map")return {true,chart()};
        if(Aether::Poolglass::action(c)||Aether::Swallow::send(c)||Aether::Swallow::drawing(c)){
            auto& m=r.model;
            auto dry=ground(feet.x,feet.y);
            if(!dry.valid||dry.wet||dry.height!=feet.z)return {false,"Stand on dry ground."};
            return r.weave(Aether::Custody::Maker,m.log.size()+1,{},feet,c,[&](int x,int y){
                int depth=0;
                const auto& origin=r.shore.crystal;
                auto hit=coast.ground({origin.x+x,origin.y+y,0},&depth);
                return hit.valid&&hit.wet&&std::abs(hit.height+depth-origin.z-feet.z)<150?depth:0;
            },Aether::Swallow::send(c)&&intact());
        }
        if(c=="mark path"){
            auto& m=r.model;
            return r.petal(9,m.log.size()+1,{},feet.x,feet.y,
                [&](int x,int y){return ground(x,y);},[](Mark,Mark){return true;});
        }
        Mark next=feet;
        if(c=="east")next.x+=100;
        else if(c=="west")next.x-=100;
        else if(c=="north")next.y+=100;
        else if(c=="south")next.y-=100;
        else return {false,"Walk back to L for station work. Try map, north, east, south, west or mark path."};
        next.z=ground(next.x,next.y).height;
        if(!step(feet,next))return {false,"Water, cliff or survey edge. Stay here and read the map."};
        if(!r.command("advance 1"))return {false,"Clock unavailable. Stay here."};
        feet=next;
        return {true,chart()};
    }
};

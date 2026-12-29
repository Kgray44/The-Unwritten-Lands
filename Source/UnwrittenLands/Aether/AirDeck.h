#pragma once
#include "Mooring.h"
#include <sstream>

namespace Aether {
// Solo practice. One hull shared with the test berth, one lift source
// shared with the timber rig. Control strokes begin and end at rest.
struct AirDeck {
    bool built=false,aloft=false;
    int riderKg=0,x=0,y=0,fore=0,side=0,light=0;
    double leftN=0,rightN=0,heat=0,potential=0;
    int shade=0,charging=0;
    // Mechanical blind. Slats cover 75% of the opening in bright sun.
    double opening(double sun)const{return shade&&sun>=.35&&sun<=1?.25:1.;}
    int dx=0,dy=0,remaining=0;
    double pending=0;
    double progress(double fraction=0)const{
        const double t=2-remaining+std::clamp(fraction,0.,1.);
        return !remaining?0.:t<=1?.5*t*t:1.-.5*(2-t)*(2-t);
    }
    double east(double fraction=0)const{return x+dx*progress(fraction);}
    double north(double fraction=0)const{return y+dy*progress(fraction);}
    bool busy()const{return riderKg||aloft;}
    bool supports(const Mooring& hull,int u,int v){
        // Two longitudinal lift stations and a lateral trim limit.
        const double load=riderKg*9.81;
        const double a=hull.liftLeft+load*(.5-u*.15);
        const double b=hull.liftRight+load*(.5+u*.15);
        if(a>1350||b>1350||std::abs(v*.30*load)>450)return false;
        leftN=a;rightN=b;fore=u;side=v;
        return true;
    }
    void land(){heat+=potential+pending;pending=0;remaining=dx=dy=0;potential=0;aloft=false;}
    void exit(){land();riderKg=fore=side=0;leftN=rightN=0;}
    void tick(Id seconds,int& source){
        const int burn=int(std::min<Id>(seconds,light));light-=burn;heat+=burn;
        const int motor=int(std::min<Id>(seconds,shade));shade-=motor;heat+=motor;
        if(!aloft)return;
        if(remaining&&seconds>=Id(remaining)){
            x+=dx;y+=dy;dx=dy=remaining=0;heat+=pending;pending=0;
        }else if(remaining)remaining-=int(seconds);
        const int cost=int(std::min<Id>(seconds,source/10))*10;
        source-=cost;heat+=cost;
        if(source<10)land();
    }
    bool command(const std::string& c,const Mooring& hull,int& source){
        if(c=="rig deck"&&!built&&!hull.suspendedJ){built=true;return true;}
        if(!built)return false;
        if(c=="strike deck"&&!busy()&&!x&&!y&&!light&&!shade){built=false;return true;}
        if(c=="sun blind"&&!shade&&source>=20+(aloft?30:0)){source-=20;shade=20;return true;}
        if(c=="open blind"&&shade){heat+=shade;shade=0;return true;}
        if(c=="deck light"&&!light&&source>=30+(aloft?30:0)){source-=30;light=30;return true;}
        if(c.starts_with("board deck ")&&!busy()){
            std::istringstream in(c.substr(11));int kg;
            if(!(in>>kg)||kg<40||kg>140||c!="board deck "+std::to_string(kg))return false;
            riderKg=kg;return supports(hull,0,0);
        }
        if(!riderKg)return false;
        if(c=="lost footing"){exit();return true;}
        if(c=="leave deck"&&!aloft){exit();return true;}
        if(c=="walk fore"&&fore<1)return supports(hull,fore+1,side);
        if(c=="walk aft"&&fore> -1)return supports(hull,fore-1,side);
        if(c=="walk left"&&side> -1)return supports(hull,fore,side-1);
        if(c=="walk right"&&side<1)return supports(hull,fore,side+1);
        const double mass=hull.mass+riderKg;
        if(c=="launch ship"&&!aloft){
            const double rise=mass*9.81*.5;
            const int cost=int(std::ceil(rise/.8));
            if(source<cost+30)return false;
            source-=cost;heat+=cost-rise;potential=rise;aloft=true;return true;
        }
        if(!aloft||remaining)return false;
        if(c=="land ship"){land();return true;}
        const int forward=int(c=="fly fore")-int(c=="fly aft");
        const int across=int(c=="fly right")-int(c=="fly left");
        if((!forward&&!across)||std::abs(x+forward)>2||y+across<0||y+across>1)return false;
        // One metre over two seconds, triangular speed profile, 1 m/s
        // peak. Passive braking dissipates kinetic work. No regeneration.
        const int cost=int(std::ceil(.5*mass/.8));
        if(source<cost+30)return false;
        source-=cost;pending=cost;dx=forward;dy=across;remaining=2;return true;
    }
    std::string status(int source)const{
        std::ostringstream out;
        out<<"deck ("<<east()<<","<<north()<<") m "<<(aloft?"flying":"landed")<<" | "<<riderKg
           <<" kg aboard ("<<fore<<","<<side<<") | supports "<<leftN<<"/"<<rightN
           <<" N | rig "<<source<<" J, brake and losses "<<heat<<" J, beacon "<<light<<" s, blind "<<shade<<" s";
        if(charging)out<<" | 10 W input, "<<charging<<" s left";
        return out.str();
    }
};
}

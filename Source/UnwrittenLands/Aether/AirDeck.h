#pragma once
#include "Mooring.h"
#include "FreeSail.h"
#include "Ridge.h"
#include <sstream>

namespace Aether {
// Bank practice. One hull shared with the test berth, one lift source
// shared with the timber rig. Control strokes begin and end at rest.
struct AirDeck : FreeSail {
    int guest=0,bow=0,beam=0;
    double flightMass=0;
    int heightCm=0,vertical=0;
    bool approaching=false,ridge=false;
    int groundCm=0;
    double extent=1.7;
    double gradeJ=0;
    std::string stopReason;
    // Coast v7 dry-land study. A rejected step leaves the hull above
    // its last admitted emergency landing patch.
    static int terrain(double eastM,double northM){return ridgeGround(eastM,northM);}
    static bool tilt(const std::string& c){
        return c=="nose up"||c=="nose down"||c=="bank left"||c=="bank right"||c=="trim level";
    }
    bool travel(Air air,int& source){
        if((pitch||roll)&&(!thrustRoom()||heightCm<30))flatten();
        auto next=*this;
        std::array<Kestrel::Vec,60> path{};
        if(!next.second(flightMass,air,heightCm*.01,ridge?&path:nullptr)){
            stopReason="speed or angular limit";return false;
        }
        const double net=next.motorJ-motorJ;
        const int cost=(pitch||roll)?4+int(std::ceil((next.positiveJ-positiveJ)/.8)):0;
        if(cost>source||cost>300){stopReason="thrust supply";return false;}
        if(ridge){
            int ground=groundCm;
            // Follow the curved trajectory, including the inside of turns.
            for(const auto& point:path){
                ground=ridgeGround(point.x,point.y,extent);
                if(ground<0||groundCm+heightCm-ground<((pitch||roll)?30:10)){
                    stopReason="terrain or landing support";return false;
                }
            }
            const int rise=ground-groundCm;
            next.heightCm-=rise;next.groundCm=ground;
            const double delta=rise*.01*flightMass*9.81;
            next.gradeJ+=delta;next.potential-=delta;
        }
        source-=cost;next.heat+=cost-net;
        *this=next;return true;
    }
    int climbCost()const{return int(std::ceil(flightMass*9.81*.05/.8));}
    bool thrustRoom()const{
        // Allow acceleration and braking at both lift stations.
        return std::max(leftN,rightN)*1.05<=1350;
    }
    void approach(){
        brake(flightMass);vertical=0;approaching=true;
    }
    void lower(int cm){
        heightCm=std::max(0,heightCm-cm);
        const double next=flightMass*9.81*heightCm*.01;
        heat+=potential-next;potential=next;
        if(!heightCm)land();
    }
    static bool control(const std::string& c){
        return tilt(c)||c=="free yaw"||c=="lock yaw"||c=="climb"||c=="descend"||c=="level"||c=="approach";
    }
    bool invited=false;
    bool built=false,aloft=false;
    int riderKg=0,fore=0,side=0,light=0;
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
        if(guest&&u==bow&&v==beam)return false;
        const double extra=guest*9.81;
        const double load=riderKg*9.81;
        const double a=hull.liftLeft+extra*(.5-bow*.15)+load*(.5-u*.15);
        const double b=hull.liftRight+extra*(.5+bow*.15)+load*(.5+u*.15);
        if(a>1350||b>1350||std::abs(.30*(v*load+beam*extra))>450)return false;
        leftN=a;rightN=b;fore=u;side=v;
        return true;
    }
    void land(){heightCm=vertical=0;approaching=false;brake(flightMass);flightMass=0;heat+=potential+pending;pending=0;remaining=dx=dy=0;potential=0;aloft=false;}
    void exit(){land();invited=false;guest=bow=beam=0;riderKg=fore=side=0;leftN=rightN=0;}
    void tick(Id seconds,int& source,Air air={}){
        const int burn=int(std::min<Id>(seconds,light));light-=burn;heat+=burn;
        const int motor=int(std::min<Id>(seconds,shade));shade-=motor;heat+=motor;
        if(!aloft)return;
        if(ridge||sailing||vertical||approaching||heightCm!=50){
            // Energy bounds powered flight. A passive governor can lower
            // the flat-bank ceiling in ten seconds even with a dead source.
            while(seconds&&aloft){
                --seconds;
                if(source<10)approach();
                if(approaching){lower(10);continue;}
                source-=10;heat+=10;
                if(vertical>0){
                    const int draw=climbCost();
                    if(source<draw+10||!thrustRoom())vertical=0;
                    else{
                        source-=draw;heightCm+=5;
                        const double rise=flightMass*9.81*.05;
                        heat+=draw-rise;potential+=rise;
                        if(heightCm>=(ridge?396:100))vertical=0;
                    }
                }else if(vertical<0){
                    lower(5);
                    if(heightCm<=10)vertical=0;
                }
                if(sailing&&!travel(air,source))approach();
                if(air.left)--air.left;
                if(source<10)approach();
            }
            return;
        }
        if(remaining&&seconds>=Id(remaining)){
            x+=dx;y+=dy;dx=dy=remaining=0;heat+=pending;pending=0;
        }else if(remaining)remaining-=int(seconds);
        const int cost=int(std::min<Id>(seconds,source/10))*10;
        source-=cost;heat+=cost;
        if(source<10)land();
    }
    bool command(const std::string& c,const Mooring& hull,int& source){
        if((c=="rig deck"||c=="rig ridge")&&!built&&!hull.suspendedJ){
            ridge=c=="rig ridge";groundCm=ridge?ridgeGround(0,0,extent):0;
            if(groundCm<0)return false;
            built=true;return true;
        }
        if(!built)return false;
        if(c=="strike deck"&&!busy()&&std::hypot(x,y)<.05&&!light&&!shade){x=y=yaw=0;built=false;return true;}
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
        if(c=="invite aboard"&&!aloft&&!guest&&!invited){invited=true;return true;}
        if(c=="sera accept deck"&&invited&&!aloft){
            invited=false;guest=60;bow=fore==1?-1:1;beam=0;
            return supports(hull,fore,side);
        }
        if(c=="sera release deck"&&(guest||invited)){
            land();invited=false;guest=bow=beam=0;
            return supports(hull,fore,side);
        }
        if(guest&&c.starts_with("sera walk ")){
            const int du=int(c=="sera walk fore")-int(c=="sera walk aft");
            const int dv=int(c=="sera walk right")-int(c=="sera walk left");
            if(!(du||dv)||std::abs(bow+du)>1||std::abs(beam+dv)>1)return false;
            bow+=du;beam+=dv;return supports(hull,fore,side);
        }
        if(c=="leave deck"&&!aloft&&!guest){exit();return true;}
        if(c=="walk fore"&&fore<1)return supports(hull,fore+1,side);
        if(c=="walk aft"&&fore> -1)return supports(hull,fore-1,side);
        if(c=="walk left"&&side> -1)return supports(hull,fore,side-1);
        if(c=="walk right"&&side<1)return supports(hull,fore,side+1);
        const double mass=hull.mass+riderKg+guest;
        if(c=="launch ship"&&!aloft&&!invited){
            const double rise=mass*9.81*.5;
            const int cost=int(std::ceil(rise/.8));
            if(source<cost+30)return false;
            source-=cost;heat+=cost-rise;stopReason.clear();flightMass=mass;heightCm=50;potential=rise;aloft=true;return true;
        }
        if(!aloft||remaining)return false;
        if(approaching)return false;
        if(c=="approach"||(c=="land ship"&&(ridge||heightCm!=50))){approach();return true;}
        if(c=="land ship"){land();return true;}
        if(c=="climb"&&vertical!=1&&heightCm<=(ridge?395:95)&&thrustRoom()&&source>=climbCost()+20){
            vertical=1;return true;
        }
        if(c=="descend"&&vertical!=-1&&heightCm>10){vertical=-1;return true;}
        if(c=="level"&&vertical){vertical=0;return true;}
        if(c=="trim level"&&(pitch||roll)){flatten();return true;}
        if(tilt(c)&&c!="trim level"&&sailing&&heightCm>=30&&thrustRoom()&&source>=20){
            const int p=pitch+2*(int(c=="nose up")-int(c=="nose down"));
            const int r=roll+2*(int(c=="bank right")-int(c=="bank left"));
            if(std::abs(p)>4||std::abs(r)>4)return false;
            pitch=p;roll=r;return true;
        }
        if(c=="free yaw"&&sailing&&!unlocked){unlocked=true;return true;}
        if(c=="lock yaw"&&unlocked){lock(mass);return true;}
        if(c=="snub rope"&&!ridge&&source>=35&&snub(mass)){source-=5;heat+=5;return true;}
        if(c=="reef sail"&&sailing){brake(mass);return true;}
        if(helm(c))return true;
        if(ridge||sailing||vertical||heightCm!=50)return false;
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
        if(aloft||yaw)out<<" | "<<heightCm<<" cm "<<(approaching?"approach":vertical>0?"climbing":vertical<0?"descending":"level")
            <<" | yaw "<<yaw*180./Kestrel::Pi<<" deg "<<(unlocked?"free":"locked")<<" | "<<omega<<" rad/s";
        if(ridge)out<<" | Coast ground "<<groundCm*.01<<" m, altitude "<<(heightCm+groundCm)*.01<<" m, grade "<<gradeJ<<" J";
        if(pitch||roll||motorJ)out<<" | pitch "<<pitch<<" bank "<<roll<<" deg, net thrust "<<motorJ<<" J";
        if(!stopReason.empty())out<<" | caught: "<<stopReason;
        if(invited)out<<" | awaiting guest";
        if(guest)out<<" | passenger "<<guest<<" kg ("<<bow<<","<<beam<<")";
        if(tension)out<<" | last rope "<<tension<<" N over "<<stretch<<" m";
        if(sailing)out<<" | sail "<<vx<<","<<vy<<" m/s helm "<<rudder;
        if(windJ||sailing)out<<" | net wind "<<windJ<<" J, dissipated "<<dissipated<<" J";
        if(charging)out<<" | 10 W input, "<<charging<<" s left";
        return out.str();
    }
};
}

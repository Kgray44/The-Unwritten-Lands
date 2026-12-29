#pragma once
#include "Field.h"
#include <cmath>
#include <sstream>

namespace Aether {
// Bank frame in metres. The sail and angled stern foil transfer momentum
// from the same local flow. The lifting frame holds the hull heading fixed.
struct FreeSail {
    double x=0,y=0,vx=0,vy=0,windJ=0,dissipated=0;
    // Paid rope take-up on the original bank bollard. Rated working
    // load includes a 2x margin to the 600 N failure load. A constant
    // tension brake dissipates kinetic energy over the measured runout.
    double stretch=0,tension=0;
    bool snub(double mass){
        const double radius=std::hypot(x,y),speed=std::hypot(vx,vy);
        if(!sailing||radius<.02||radius>=2||speed<.01)return false;
        const double radial=(x*vx+y*vy)/(speed*radius);
        if(radial<.95)return false;
        // The running fairlead follows the heading. Require a near
        // radial departure and include the change in line angle.
        const double room=std::min(.35,2.-radius);
        const double pull=kinetic(mass)/(room*radial);
        if(!(pull>0&&pull<=300))return false;
        stretch=room;tension=pull;
        x+=room*vx/speed;y+=room*vy/speed;
        brake(mass);return true;
    }
    bool sailing=false;
    int rudder=0,windX=0,windY=0;
    double kinetic(double mass)const{return .5*mass*(vx*vx+vy*vy);}
    void brake(double mass){
        dissipated+=kinetic(mass);
        sailing=false;vx=vy=0;rudder=windX=windY=0;
    }
    bool helm(const std::string& c){
        if(c=="spread sail"&&!sailing){sailing=true;return true;}
        if(!sailing)return false;
        if(c=="turn port"||c=="turn starboard"||c=="straight"){
            rudder=int(c=="turn starboard")-int(c=="turn port");return true;
        }
        // Signed cm/s observations recorded for deterministic journal replay.
        if(c.starts_with("breeze ")){
            std::istringstream in(c.substr(7));int a,b;
            if(!(in>>a>>b)||a< -1200||a>1200||b< -1200||b>1200||
                c!="breeze "+std::to_string(a)+" "+std::to_string(b))return false;
            windX=a;windY=b;return true;
        }
        return false;
    }
    bool second(double mass,const Air& air){
        constexpr double dt=1./60;
        for(int n=0;n<60;++n){
            auto local=air.sample({1,1,30.,{windX*.01,windY*.01,0},1,0,0,0,1},
                                  {x,y,1},true,(n+.5)*dt);
            if(!local.Valid)return false;
            const auto w=local.Wind;
            const double u=w.x-vx,v=w.y-vy;
            const double a=.65*rudder,b=std::sqrt(1-a*a);
            const double slip=a*u+b*v;
            const double foil=.5*1.225*1.2*slip*std::abs(slip);
            const double fx=.5*1.225*2*u*std::abs(u)+a*foil,fy=b*foil;
            // Limit energy extracted from a paid disturbance to its
            // instantaneous budget. Never credit braking back to the rig.
            const double power=fx*w.x+fy*w.y;
            const double scale=air.left&&power>air.power()?air.power()/power:1.;
            const double before=kinetic(mass);
            const double nextX=vx+dt*scale*fx/mass,nextY=vy+dt*scale*fy/mass;
            if(std::hypot(nextX,nextY)>3)return false;
            vx=nextX;vy=nextY;x+=dt*vx;y+=dt*vy;
            windJ+=dt*scale*power;
            dissipated+=before+dt*scale*power-kinetic(mass);
        }
        return true;
    }
};
}

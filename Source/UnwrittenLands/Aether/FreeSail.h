#pragma once
#include <array>
#include "Field.h"
#include <cmath>
#include <sstream>

namespace Aether {
// Bank frame in metres. The sail and angled stern foil transfer momentum
// from the same local flow. The pilot can release the heading brake.
struct FreeSail {
    double yaw=0,omega=0;
    // Degrees. Positive pitch tips the bow up. Positive bank tips right.
    int pitch=0,roll=0;
    double motorJ=0,positiveJ=0;
    void flatten(){pitch=roll=0;}
    bool unlocked=false;
    // 3 m by 1.5 m distributed hull and load, uniform plate approximation.
    double hullCorrection=0;
    double inertia(double mass)const{return mass*(9.+2.25)/12.+hullCorrection;}
    void lock(double mass){
        dissipated+=.5*inertia(mass)*omega*omega;
        omega=0;unlocked=false;
    }
    double x=0,y=0,vx=0,vy=0,windJ=0,dissipated=0;
    // Paid rope take-up on the original bank bollard. Rated working
    // load includes a 2x margin to the 600 N failure load. A constant
    // tension brake dissipates kinetic energy over the measured runout.
    double stretch=0,tension=0;
    bool snub(double mass){
        const double radius=std::hypot(x,y),speed=std::hypot(vx,vy);
        if(!sailing||pitch||roll||unlocked||radius<.02||radius>=2||speed<.01)return false;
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
    double kinetic(double mass)const{return .5*(mass*(vx*vx+vy*vy)+inertia(mass)*omega*omega);}
    void brake(double mass){
        dissipated+=kinetic(mass);
        flatten();omega=0;unlocked=false;sailing=false;vx=vy=0;rudder=windX=windY=0;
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
    bool second(double mass,const Air& air,double height=.5,std::array<Kestrel::Vec,60>* path=nullptr){
        constexpr double dt=1./60;
        for(int n=0;n<60;++n){
            auto local=air.sample({1,1,30.,{windX*.01,windY*.01,0},1,0,0,0,1},
                                  {x,y,height+.5},true,(n+.5)*dt);
            if(!local.Valid)return false;
            const auto w=local.Wind;
            const double cs=std::cos(yaw),sn=std::sin(yaw);
            const double u=cs*(w.x-vx)+sn*(w.y-vy);
            // At the foil 1.3 m aft the angular velocity contributes
            // negative transverse speed in the moving hull frame.
            const double v=-sn*(w.x-vx)+cs*(w.y-vy)+1.3*omega;
            const double a=(unlocked?-.65:.65)*rudder,b=std::sqrt(1-a*a);
            const double slip=a*u+b*v;
            const double foil=.5*1.225*1.2*slip*std::abs(slip);
            const double forward=.5*1.225*2*u*std::abs(u)+a*foil,lateral=b*foil;
            const double fx=cs*forward-sn*lateral,fy=sn*forward+cs*lateral;
            const double torque=unlocked?-1.3*lateral:0.;
            // Limit energy extracted from a paid disturbance to its
            // instantaneous budget. Never credit braking back to the rig.
            const double power=fx*w.x+fy*w.y;
            const double scale=air.left&&power>air.power()?air.power()/power:1.;
            // Differential lift keeps the vertical resultant at mg.
            // Resolve horizontal work at midpoint velocity, including
            // any opposing wind. Negative motor work goes to the brake.
            const double drive=-mass*9.81*std::tan(pitch*Kestrel::Pi/180.);
            const double cross=mass*9.81*std::tan(roll*Kestrel::Pi/180.);
            const double tx=drive*cs-cross*sn,ty=drive*sn+cross*cs;
            const double before=kinetic(mass);
            const double nextX=vx+dt*(scale*fx+tx)/mass,nextY=vy+dt*(scale*fy+ty)/mass;
            const double spin=omega+dt*scale*torque/inertia(mass);
            if(std::hypot(nextX,nextY)>3||std::abs(spin)>.6)return false;
            const double work=.5*dt*(tx*(vx+nextX)+ty*(vy+nextY));
            motorJ+=work;positiveJ+=std::max(0.,work);
            omega=spin;yaw=std::remainder(yaw+omega*dt,2*Kestrel::Pi);
            vx=nextX;vy=nextY;x+=dt*vx;y+=dt*vy;
            if(path)(*path)[n]={x,y,0};
            windJ+=dt*scale*power;
            dissipated+=before+dt*scale*power+work-kinetic(mass);
        }
        return true;
    }
};
}

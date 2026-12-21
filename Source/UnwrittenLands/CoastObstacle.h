#pragma once
#include "CoastLandform.h"

namespace Coast
{
// Reproduce the same accepted sites for both flow and mesh placement.
// Sample original terrain for acceptance, then seat the mesh on the bed.
struct StoneSite
{
    double X,Y,GroundCm,Scale,Yaw,Roll,ScaleY,ScaleZ;
};

template<class Height>
inline bool BoulderAt(const Field& f,int i,int j,bool coves,const Height& z,StoneSite& site)
{
    auto rand01=[&](int salt){return Unit(f.Seed,i,j,32+salt);};
    const double x=(i+.12+rand01(0)*.76)*5.5,y=(j+.12+rand01(1)*.76)*5.5;
    const double d2=x*x+y*y;
    if (d2>.90*f.Radius*f.Radius || d2<36. || (x>0. && std::abs(y)<3.)) return false;
    const double step=f.Radius/128.,u=x/step+128.,v=y/step+128.;
    const int k=int(v)*257+int(u);
    const double a=u-int(u),b=v-int(v);
    const double h=a+b<=1. ? z(k)*(1.-a-b)+z(k+1)*a+z(k+257)*b
                            : z(k+258)*(a+b-1.)+z(k+1)*(1.-b)+z(k+257)*(1.-a);
    if (h< -30.) return false;
    const double slope=std::max(std::abs(z(k+1)-z(k)),std::abs(z(k+257)-z(k)))/(100.*step);
    double odds=.042+.24*Ramp(.18,.6,slope);
    if (coves && h<3100.)
    {
        const auto shore=LandformAt(f,x,y,h*.01);
        odds=odds*(1.-.94*shore.Sand)+.26*shore.Rock+.16*shore.Shelf;
    }
    if (rand01(2)>odds) return false;
    const double scale=.22+1.55*rand01(3);
    site={x,y,h,scale,rand01(4)*360.,(rand01(5)-.5)*40.,scale*(.83+.34*rand01(6)),scale*(.78+.44*rand01(7))};
    return true;
}

// Optional construction-time sample, separate from the flow stored for
// gameplay. Only exposed upstream faces can throw water into the air.
struct RockStrike
{
    double Energy=0., NX=0., NY=0.;
    int Index=-1;
};

// Input is proportional to squared incident speed. Use the same local
// velocity multiplier as the fitted reach before compressing for display.
inline double Whitewater(double energy,double gain)
{
    if (energy<=0. || gain<=0.) return 0.;
    const double fitted=energy*gain*gain;
    return fitted/(.48+fitted);
}

// Elliptical waterline approximation in metres. Divert streamlines around
// the rock before the discharge fit so the passing lanes carry the flux.
struct ChannelRock
{
    double X,Y,U,V,A,B,Top;
    // The grid stores already-diverted velocities. Interpolation can put a
    // normal component back across the curved waterline within half a cell.
    template<class Slip>
    bool Waterline(double x,double y,double level,double pitch,Slip slip) const
    {
        if (level>Top) return true;
        const double dx=x-X,dy=y-Y;
        // The normalized support radius is never greater than 1.4.
        const double reach=1.4*std::max(A,B);
        if (dx*dx+dy*dy>reach*reach) return true;
        const double a=(dx*U+dy*V)/A,b=(dy*U-dx*V)/B;
        const double rr=a*a+b*b;
        if (rr<1.) return false;
        const double width=std::min(.5*pitch,.4*std::min(A,B));
        const double limit=1.+width/std::min(A,B);
        if (rr>=limit*limit) return true;
        const double rx=U*a/A-V*b/B,ry=V*a/A+U*b/B;
        const double length=std::sqrt(rx*rx+ry*ry);
        // Distance to the tangent plane at the radial intersection.
        const double gap=(rr-std::sqrt(rr))/length;
        if (gap<width) slip(rx/length,ry/length,1.-Ramp(0.,width,gap));
        return true;
    }

    // Project a final interpolated velocity in the island frame. Position,
    // level and pitch are metres. Velocity can be in either m/s or cm/s.
    // A blocked sample retains the water stage for wading and recovery.
    bool Constrain(double x,double y,double level,double pitch,double& vx,double& vy) const
    {
        const bool outside=Waterline(x,y,level,pitch,[&](double nx,double ny,double w){
            const double correction=w*(vx*nx+vy*ny);
            vx-=correction*nx;
            vy-=correction*ny;
        });
        if (!outside) vx=vy=0.;
        return outside;
    }

    void Divert(double x,double y,double level,double& vx,double& vy,double& eddy,
                RockStrike* strike=nullptr,int index=0) const
    {
        const double dx=x-X,dy=y-Y,reach=3.6*std::max(A,B);
        if (dx*dx+dy*dy>=reach*reach || level>Top+.16) return;
        const double a=(dx*U+dy*V)/A,b=(dy*U-dx*V)/B;
        const double rr=a*a+b*b;
        if (rr>=12.96) return;
        const double speed=std::hypot(vx,vy);
        if (speed<1.e-6) return;
        const double radius=std::sqrt(rr);
        const double support=1.-Ramp(Top-.035,Top+.16,level);
        const double proximityWeight=support*(1.-Ramp(1.05,3.6,radius));
        const double ux=vx/speed,uy=vy/speed;
        const double rx=U*a/A-V*b/B,ry=V*a/A+U*b/B;
        const double length=std::max(.00001,std::hypot(rx,ry));
        const double nx=rx/length,ny=ry/length;
        const double face=ux*nx+uy*ny;
        // Limit the return flow to the sheltered wake, not the whole
        // downstream cone. Leave both accelerated shoulders open.
        const double beam=std::hypot(A*(uy*U-ux*V),B*(ux*U+uy*V));
        const double shadow=Ramp(.34,.94,face)*Ramp(1.,1.53,radius)*(1.-Ramp(1.75,3.3,radius))
            *(1.-Ramp(.15,.97,std::abs(ux*dy-uy*dx)/beam));
        const double surface=1.-support*(1.-Ramp(.97,1.14,radius));
        const double turn=proximityWeight/std::max(1.,rr);
        // No normal velocity at the rim. Paired return lobes turn back
        // toward the shoulders in the separated wake.
        const double along=1.+turn-1.48*shadow*support;
        vx=surface*speed*(along*ux-2.*turn*face*nx);
        vy=surface*speed*(along*uy-2.*turn*face*ny);
        const double hit=std::max(0.,-face);
        const double pressure=proximityWeight*(.2+.8*hit*hit)*(1.-Ramp(1.,1.85,radius));
        // Do not clip fast approaches before the discharge fit. A slow
        // post-impact velocity at the nose can still conceal a hard stop.
        eddy=std::max(eddy,speed*speed*(pressure+support*shadow*.65));
        if (strike && radius>=1. && hit>0. && level<Top)
        {
            const double energy=speed*speed*hit*hit*proximityWeight*(1.-Ramp(1.1,1.7,radius))*Ramp(0.,.12,Top-level);
            if (energy>strike->Energy) *strike={energy,nx,ny,index};
        }
    }
};
}

#include "../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>
using namespace Coast;

static void TracerBoundary()
{
    // Noncircular, rotated and off the origin. Test both sides of the
    // rim, as well as the three cases where motion must be unchanged.
    const ChannelRock r{5.,-3.,.8,.6,.65,.31,.7};
    int contacts=0;
    for (int i=0;i<360;++i)
    {
        const double a=std::cos(i*.017453292519943295),b=std::sin(i*.017453292519943295);
        const double dx=a*r.A*r.U-b*r.B*r.V,dy=a*r.A*r.V+b*r.B*r.U;
        const auto point=[&](double scale,double level){
            const double px=r.X+scale*dx,py=r.Y+scale*dy;
            double u=1.2,v=-.8;
            const bool pass=r.Constrain(px,py,level,.25,u,v);
            if (!pass) assert(u==0. && v==0.);
            if (scale>1.4 || level>r.Top) assert(pass && u==1.2 && v==-.8);
            const bool outside=r.Waterline(px,py,level,.25,[&](double nx,double ny,double w){
                ++contacts;
                assert(std::abs(nx*u+ny*v-(1.-w)*(nx*1.2-ny*.8))<1.e-12);
                assert(std::abs(ny*u-nx*v-(ny*1.2+nx*.8))<1.e-12);
                assert(std::abs(nx*nx+ny*ny-1.)<1.e-12);
                assert(nx*dx+ny*dy>0.);
                const double tx=-b*r.A*r.U-a*r.B*r.V,ty=-b*r.A*r.V+a*r.B*r.U;
                assert(std::abs(tx*nx+ty*ny)<1.e-12);
                if (scale<1.001) assert(w>.99999);
                else assert(w>0. && w<1.);
                const double vx=tx-1.5*nx,vy=ty-1.5*ny;
                const double proj=w*(vx*nx+vy*ny);
                const double x=vx-proj*nx,y=vy-proj*ny;
                assert(x*x+y*y<=vx*vx+vy*vy);
                assert(std::abs(x*tx+y*ty-tx*tx-ty*ty)<1.e-12);
            });
            assert(pass==outside);
            return pass;
        };
        assert(!point(.99,.7));
        assert(point(1.00001,.7));
        assert(point(1.08,.6));
        assert(point(1.5,.7));
        assert(point(.5,.71));
        assert(contacts==2*(i+1));
    }
    std::puts("PASS 360 rotated waterlines and submerged clearance");
}

int main()
{
    TracerBoundary();
    const ChannelRock stone{0.,0.,1.,0.,.6,.5,1.};
    auto sample=[&](double x,double y,double speed,double z=0.) {
        RillVertex v;
        v.VX=speed;
        stone.Divert(x,y,z,v.VX,v.VY,v.Eddy);
        assert(std::isfinite(v.VX+v.VY+v.Eddy));
        return v;
    };
    assert(sample(0.,0.,1.).VX==0. && sample(-.55,0.,1.).VX==0.);
    assert(sample(0.,0.,1.,1.2).VX==1. && sample(-3.,0.,1.).VX==1.);
    const auto l=sample(-.6,.35,1.),r=sample(-.6,-.35,1.);
    assert(l.VY>0. && l.VY==-r.VY && l.VX==r.VX);
    assert(sample(.98,0.,1.).VX<0. && sample(0.,.6,1.).VX>1.);
    assert(sample(-.7,0.,.95).Eddy>sample(-.7,0.,.4).Eddy);
    assert(sample(-.7,0.,.95).Eddy>sample(0.,.58,.95).Eddy);
    for (double x : {-2.,-.9,-.6,0.,.4,.97,1.5,2.})
    {
        Discharge::Section s;
        for (int i=0;i<48;++i)
        {
            const auto v=sample(x,(i-23.5)*.06,1.);
            s.Add(.06*.28,v.VX,v.VY);
        }
        assert(std::abs(s.Flow(s.Fit(.47))-.47)<.0001);
    }
    for (unsigned seed : {1166u,31u,109u,456u,3328u})
    {
        Field f{seed,512.,84.};
        std::vector<double> ground(257*257);
        for (int k=0;k<257*257;k++)
            ground[k]=100.*TerrainHeight(f,5,4.*(k%257-128),4.*(k/257-128));
        auto h=[&](int k){return ground.at(k);};
        Rill course;
        course.Build(f,TraceCreek(f,5,true,h),h,true,true);
        int count=0,in=0,bank=0;
        for (int y=-93;y<93;y++) for(int x=-93;x<93;x++)
        {
            StoneSite site;
            if (!BoulderAt(f,x,y,true,h,site)) continue;
            ++count;
            auto v=course.Vertex(f,site.X,site.Y,site.GroundCm*.01);
            if (v.Depth>0.) ++in;
            else if (v.Gravel>0.) ++bank;
        }
        printf("seed %u boulders %d in stream %d on bank %d\n",seed,count,in,bank);
        assert(count>0);
    }
    puts("PASS deflection, pressure, return flow, eight fitted sections");
}

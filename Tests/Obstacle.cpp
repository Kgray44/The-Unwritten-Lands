#include "../Source/UnwrittenLands/CoastDischarge.h"
#include <cassert>
#include <cstdio>
using namespace Coast;

int main()
{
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

#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/LivingAir.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
struct Course{double EndHeight=0,MaxHeight=35,Seconds=0,Work=0,Residual=0;};
static Course Run(const Rig& rig,int hz,int mode){
    Scenario s{35,{12,0,-1.7},{0,mode<3?6.:0.,0},0,0,true};s.InitiallyLoaded=true;s.Density=1.2;
    if(mode==2)s.Wind.y=-6;
    Course c;
    const Thermal thermal{1,{55,0,0},{},0,210,46,70,4};
    auto res=Fly(rig,s,hz,60,[&](const FlightPoint& p){if(p.Seconds<=10+1e-9){c.EndHeight=p.Position.z;c.MaxHeight=std::max(c.MaxHeight,p.Position.z);c.Work=p.AirWorkJ;}},[&](Vec p,double t,Vec w){
        if(mode==0||mode==3)return w;
        const AirFacts a{1,1,t+100.,w,1,0,mode<3?.55:0.,0,mode==5?0.:1.};
        const auto result=SampleAir(a,p,true,mode>=4?std::span<const Thermal>{&thermal,1}:std::span<const Thermal>{});
        return result.Valid?result.Wind:w;
    },[](double,Vec,Vec,Controls c){c.GroundCourseYaw=true;return c;});
    Check(res.Valid,"valid scenario");c.Seconds=res.Time;c.Residual=res.MaxEnergyResidualJ;return c;
}
int main(){auto r=Derive(Example(Archetype::Sparrow)).R;r.OpenSeconds=.45;r.FoldSeconds=1.35;
    for(int hz:{120,240}){
        auto base=Run(r,hz,0),ridge=Run(r,hz,1),reverse=Run(r,hz,2),still=Run(r,hz,3),thermal=Run(r,hz,4),dark=Run(r,hz,5);
        Check(ridge.EndHeight>35&&ridge.EndHeight>base.EndHeight+15,"ridge gives actual solver altitude gain");
        Check(reverse.Seconds<10&&reverse.EndHeight<base.EndHeight,"reverse loses lift");
        Check(thermal.EndHeight>35&&thermal.MaxHeight>40&&std::abs(dark.EndHeight-still.EndHeight)<1e-6,"thermal gain, heating disabled matches still");
        Check(ridge.Work>base.Work&&thermal.Work>still.Work,"external air work supports gain");
        std::printf("%d Hz baseline %.3f ridge %.3f reverse landing %.3fs still %.3f thermal %.3f max %.3f dark %.3f; ridge work %.3fJ thermal work %.3fJ\n",hz,base.EndHeight,ridge.EndHeight,reverse.Seconds,still.EndHeight,thermal.EndHeight,thermal.MaxHeight,dark.EndHeight,ridge.Work,thermal.Work);
    }
}
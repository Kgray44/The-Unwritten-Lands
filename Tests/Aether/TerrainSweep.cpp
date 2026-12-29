// Independent control. Evaluate the Coast vertices without the flight cache.
#include "Aether/AirDeck.h"
#include <cassert>
#include <iostream>
using namespace Aether;
static int surface(double x,double y){
    const Coast::Field field{1166,512.,84.};
    auto point=[&](int a,int b){return Coast::TerrainHeight(field,7,4.*a,4.*b);};
    int lo=10000,hi=0;
    for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b){
        auto f=Coast::RillFace((x+1.7*a-248)/4,(y+1.7*b-240)/4);
        double z=f.At(point(f.X,f.Y),point(f.X+f.Step,f.Y),point(f.X,f.Y+f.Step));
        if(!(z>=2&&z<=100))return -1;
        lo=std::min(lo,int(std::floor(z*100)));
        hi=std::max(hi,int(std::ceil(z*100)));
    }
    return hi-lo>85?-1:hi;
}
int main(){
    for(int x=-28;x<=28;x+=2)for(int y=-28;y<=28;y+=2)
        assert(ridgeGround(x,y)==surface(x,y));
    for(double x:{28.0001,-28.0001,double(INFINITY),double(NAN)})
        assert(ridgeGround(x,0)<0&&ridgeGround(0,x)<0);
    int cases=0,stops=0;
    double worst=0;
    for(int rider:{40,80,140})for(int pitch=-2;pitch<=2;++pitch)for(int bank=-2;bank<=2;++bank)
    for(int u:{-400,0,400})for(int v:{-400,0,400}){
        AirDeck d;
        Mooring hull;
        int source=2500;
        auto run=[&](std::string cmd){assert(d.command(cmd,hull,source));};
        run("rig ridge");
        run("board deck "+std::to_string(rider));
        run("launch ship");
        run("spread sail");
        run("breeze "+std::to_string(u)+" "+std::to_string(v));
        for(int i=0;i<std::abs(pitch);++i)run(pitch<0?"nose down":"nose up");
        for(int i=0;i<std::abs(bank);++i)run(bank<0?"bank left":"bank right");
        auto split=d;
        int other=source;
        d.tick(9,source);
        for(int i=0;i<9;++i){
            const double prior=split.heat;
            split.tick(1,other);
            assert(split.heat>=prior-1e-9&&split.dissipated>=-1e-9&&other>=0);
        }
        assert(d.x==split.x&&d.y==split.y&&source==other&&d.heightCm==split.heightCm);
        assert(d.groundCm==surface(d.x,d.y)&&d.groundCm>=200);
        if(!d.stopReason.empty())++stops;
        run("lost footing");
        assert(!d.aloft&&!d.heightCm&&!d.pitch&&!d.roll&&!d.potential);
        worst=std::max(worst,std::abs(source+d.gradeJ+d.heat+d.dissipated-d.windJ-2500));
        assert(worst<1e-7);
        ++cases;
    }
    std::cout<<"PASS 841 Coast samples, "<<cases<<" flights, "<<stops<<" stops, worst "<<worst<<" J\n";
}

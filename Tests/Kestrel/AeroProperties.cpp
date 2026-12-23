#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    std::mt19937 random(911);
    std::uniform_real_distribution<double> vel(-40,40),angle(-1.4,1.4),fraction(0,1);
    double MaxOrthogonal=0;
    for(int i=0;i<5000;++i){
        const auto R=Derive(Example(static_cast<Archetype>(i%3))).R;
        const Vec v{vel(random),vel(random),vel(random)},w{vel(random)*.2,vel(random)*.2,vel(random)*.2};
        const auto f=Forces(R,v,w,1.2,{angle(random),angle(random),angle(random)},fraction(random));
        Check(f.Valid&&f.Total.Finite(1e7)&&f.Acceleration.Finite(1e5),"finite supported domain");
        const auto u=v-w;
        const auto orthogonal=std::abs(f.Lift.Dot(u));
        MaxOrthogonal=std::max(MaxOrthogonal,orthogonal);
        Check(orthogonal<1e-7*std::max(1.,f.Lift.Length()*u.Length()),"lift perpendicular to relative air");
        Check(f.Drag.Dot(u)<=1e-7,"drag always dissipative relative to air");
    }
    std::array<Rig,24> fleet{};
    for(std::size_t i=0;i<fleet.size();++i)fleet[i]=Derive(Example(static_cast<Archetype>(i%3))).R;
    double sum=0;const auto start=std::chrono::steady_clock::now();
    for(int tick=0;tick<1200;++tick)for(std::size_t i=0;i<fleet.size();++i){
        const auto f=Forces(fleet[i],{12+i*.1,0,-2},{.4,1,0},1.2,{tick*.00001,.1,.1},1);
        if(f.Valid)sum+=f.Total.z;
    }
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    Check(std::isfinite(sum)&&sum>0,"all fleet samples valid");
    std::printf("PASS Kestrel 5000 randomized force checks, max orthogonal residual %.8g; 24 rigs x1200 force samples %.3f ms; aggregate %.0f\n",MaxOrthogonal,ms,sum);
}

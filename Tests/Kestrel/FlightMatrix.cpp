#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const auto R=StockRig();double prior=0;
    for(double h:{5.,20.,50.,100.,250.,500.,1000.}){
        const auto f=Fly(R,{h,{8,0,0},{},0,0,true},120);
        Check(f.Valid&&f.Time>=prior&&f.Position.x>=0,"finite height matrix");
        Check(f.MaxEnergyResidualJ<.01,"bounded still-air energy error");
        std::printf("height %.0f: contact %d, %.3f s, %.2f m, energy error %.4f J\n",h,int(f.Landed),f.Time,f.Position.x,f.MaxEnergyResidualJ);
        prior=f.Time;
    }
    Scenario normal{100,{8,0,0},{},0,0,true};
    auto base=Fly(R,normal);
    auto delayed=normal;delayed.DeployAtSeconds=2;
    Check(Fly(R,delayed).LoadedSeconds<base.LoadedSeconds,"late opening costs usable flight time");
    auto hitch=normal;hitch.HitchEveryFrames=17;
    auto hit=Fly(R,hitch,120,165);
    Check(hit.Valid&&std::abs(hit.Position.x-base.Position.x)<.001&&std::abs(hit.Time-base.Time)<.001,"hitch presentation does not change substeps");
    auto cross=normal;cross.Wind={0,4,0};cross.InitialVelocity={8,4,0}; // match initial air-relative velocity
    Check(Fly(R,cross).Position.y>20,"crosswind drifts flight");
    auto head=normal;head.Wind={-4,0,0};head.InitialVelocity={4,0,0};
    auto tail=normal;tail.Wind={4,0,0};tail.InitialVelocity={12,0,0};
    Check(Fly(R,tail).Position.x>Fly(R,head).Position.x,"ground range changes by wind");
    const auto before=std::chrono::steady_clock::now();
    double total=0;
    for(int i=0;i<24;++i){auto s=normal;s.Bank=(i-12)/24.;total+=Fly(R,s,120).Time;}
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();
    Check(total>0,"24 independent trajectories");
    std::printf("PASS Kestrel height, late opening, hitch, wind and 24 sequential glider fixtures: %.3f ms (not frame time)\n",ms);
}

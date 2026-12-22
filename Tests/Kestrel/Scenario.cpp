#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const auto R=StockRig();
    const auto bare=Fly(R,{0,{0,0,5},{},0,0,false},120);
    const auto flat=Fly(R,{0,{0,0,5},{},0,0,true},120);
    Check(bare.Valid&&flat.Valid&&bare.Landed&&flat.Landed,"both jump fixtures finish");
    Check(flat.Time-bare.Time<=.25 && flat.Position.x-bare.Position.x<=1.,"matched standing jump target");
    const auto ridge=Fly(R,{100,{8,0,0},{},0,0,true},120);
    Check(ridge.Valid&&ridge.Landed&&ridge.LoadedSeconds>=5,"elevated loaded flight");
    const auto bank=Fly(R,{100,{8,0,0},{},0,.45,true},120);
    const auto left=Fly(R,{100,{8,0,0},{},0,-.45,true},120);
    Check(bank.Valid&&left.Valid&&bank.Position.y>0&&left.Position.y<0,"mirrored intentional destinations");
    Check((bank.Position-left.Position).Length()>R.SpanM,"two separated landing choices");
    Check(ridge.MaxEnergyResidualJ<.01,"calm midpoint work check");
    Scenario cycle{100,{8,0,0},{},0,0,true};cycle.FoldAtSeconds=3;cycle.ReopenAtSeconds=4;
    const auto folded=Fly(R,cycle,120);
    Check(folded.Valid&&folded.Landed&&folded.MaxEnergyResidualJ<12,"no free energy on repeated fold/open");
    Scenario thermal{100,{8,0,0},{},0,0,true};
    const auto lifted=Fly(R,thermal,120,60,NoTrace{},[](Vec,double,Vec){return Vec{0,0,2.0};});
    Check(lifted.Valid && lifted.Time>ridge.Time,"moving air changes endurance");
    const auto fine=Fly(R,{100,{8,0,0},{},0,0,true},240);
    Check(std::abs(fine.Position.x-ridge.Position.x)<1.5&&std::abs(fine.Time-ridge.Time)<.3,"half-step convergence");
    for(int hz:{30,60,120,165}){
        const auto f=Fly(R,{100,{8,0,0},{},0,0,true},120,hz);
        Check(f.Valid&&std::abs(f.Position.x-ridge.Position.x)<.01,"fixed substeps independent of presentation cadence");
    }
    std::printf("PASS Kestrel scenario: flat %.3f→%.3f s, ridge %.3f s / %.1f m, banks %.1f / %.1f m, max energy residual %.4f J\n",bare.Time,flat.Time,ridge.Time,ridge.Position.x,bank.Position.y,left.Position.y,ridge.MaxEnergyResidualJ);
}

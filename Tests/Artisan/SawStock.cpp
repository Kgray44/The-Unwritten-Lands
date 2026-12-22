#include "../../Source/UnwrittenLands/Artisan/SawStock.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    // Host measured a detached tapered trunk, with a conservative continuous
    // sound rectangle at each survey station. Separate source identity from tree.
    TimberStock source{1,20,4,4600,3500000000LL,1750000,350000,3,{{{0,1000,700,true},{2300,1050,750,true},{4600,1000,700,true}}}};
    auto shape=SawRequest{1,20,4,21,22,4600,900,550,5};
    auto p=PlanSawStock(source,shape,true,true);
    Check(p.Valid&&p.Blank.Id==21&&p.Blank.LengthMm==4600&&p.Blank.DryGrams+p.RemnantDry+p.KerfDry==source.DryGrams,"measured billet exact source material");
    Check(WaterGrams(p.Blank)+p.RemnantWater+p.KerfWater==source.WaterGrams,"water carried to later transformation");
    auto wide=shape;wide.WidthMm=1000;
    Check(!PlanSawStock(source,wide,true,true).Valid,"cut allowance cannot exceed sound material");
    auto unknown=source;unknown.Stations[1].Known=false;
    Check(!PlanSawStock(unknown,shape,true,true).Valid,"unrevealed interior not certified");
    Check(!PlanSawStock(source,shape,false,true).Valid&&!PlanSawStock(source,shape,true,false).Valid,"rights and output capacity");
    std::puts("PASS Artisan full-trunk stock proposal conserves exact dry and water mass");
}

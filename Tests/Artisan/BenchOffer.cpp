#include "../../Source/UnwrittenLands/Artisan/BenchOffer.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Billet b{1,10,4,1400,200,40,5600,250000,true,{}};
    BenchFocus f{77,88,{true,true,true},true};
    auto offer=PaintBench(b,f,100);
    Check(offer.Visible&&offer.Ready&&offer.Shape.Count==4,"single useful bench intention");
    auto denied=f;denied.Reachable=false;
    Check(!PaintBench(b,denied,100).Visible,"no distant source offer");
    auto claims=NewClaims(1);const std::array<StockPiece,1> stock{{{10,1400,{},false,true}}};
    Check(UpdateClaims(claims,{1,1,0,2,3,ClaimStep::Reserve,10,{0,1400}},stock,true)==ClaimResult::Applied,"reserve");
    Check(UpdateClaims(claims,{1,2,1,2,3,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage");
    const std::array<std::uint64_t,1> live{{10}};
    PaddleOrder order{{1,3,2,2,3,ClaimStep::Consume},4,11,12,offer.Shape};
    Check(SubmitBench(offer,b,f,100,claims,order,stock,live).Status==CutStatus::Ready,"painted exact offer uses actual QM claim");
    auto changed=b;changed.Revision++;
    Check(SubmitBench(offer,changed,f,100,claims,order,stock,live).Status!=CutStatus::Ready,"source changed");
    auto swapped=f;swapped.Actor=99;
    Check(SubmitBench(offer,b,swapped,100,claims,order,stock,live).Status==CutStatus::Denied,"different actor");
    Check(SubmitBench(offer,b,f,999,claims,order,stock,live).Status!=CutStatus::Ready,"stale frame");
    std::puts("PASS Artisan bench offer: one focus action, fresh permission and no stale commit");
}

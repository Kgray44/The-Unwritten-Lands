#include "../../Source/UnwrittenLands/Artisan/ArtisanRecords.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Billet b{1,10,4,1400,200,40,5600,250000,true,{}};
    auto p=DefaultPaddle(b);
    Check(p.Count==4,"working default offered");
    auto v=AssessPaddle(b,p,true);
    Check(v.Status==FitStatus::Ready,"paddle fits observed source");
    Check(v.DryOutput+v.DryOffcut+v.DryWaste==b.DryGrams,"conserved solids");
    Check(v.WaterOutput+v.WaterOffcut+v.WaterWaste==1400,"conserved water");
    Check(v.BladeAreaM2>0 && v.CenterM>0 && v.SwingKgM2>0,"derived usable geometry");
    Check(v.OffcutWidthMm>0 && v.DryOffcut>0,"useful continuous remainder");
    auto narrow=p;narrow.Parts[0].WidthMm-=10;
    Check(AssessPaddle(b,narrow,true).BladeAreaM2<v.BladeAreaM2,"geometry changes area");
    auto invalid=p;invalid.Parts[0].WidthMm=201;
    Check(AssessPaddle(b,invalid,true).Status==FitStatus::DoesNotFit,"no overlapping geometry");
    auto unknown=b;unknown.InteriorKnown=false;
    Check(AssessPaddle(unknown,p,true).Status==FitStatus::Unknown,"unknown interior not certified");
    auto knot=b;knot.Defects[0]={10,60,0,100};
    Check(AssessPaddle(knot,p,true).Status==FitStatus::Defect,"known defect intersects blade");
    const std::array<StockPiece,1> stock{{{10,1400,{},false,true}}};
    const std::array<std::uint64_t,1> live{{10}};
    auto claims=NewClaims(1);
    Check(UpdateClaims(claims,{1,1,0,2,3,ClaimStep::Reserve,10,{0,1400}},stock,true)==ClaimResult::Applied,"reserve billet");
    Check(UpdateClaims(claims,{1,2,1,2,3,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage billet");
    auto before=claims;
    PaddleOrder o{{1,3,2,2,3,ClaimStep::Consume},4,11,12,p};
    auto tx=PlanPaddle(claims,b,o,stock,live,{true,true,true});
    Check(tx.Status==CutStatus::Ready && tx.Claims.Entries[0].Status==ClaimStatus::Consumed && claims==before,"one atomic owner proposal");
    Check(tx.Geometry==v,"assisted and explicit physical plan identical");
    Check(PlanPaddle(claims,b,o,stock,live,{true,false,true}).Status==CutStatus::Denied,"no tool no cut");
    auto stale=o;stale.SourceRevision++;
    Check(PlanPaddle(claims,b,stale,stock,live,{true,true,true}).Status!=CutStatus::Ready,"stale source denied");
    const std::array<std::uint64_t,2> outputs{{11,12}};
    Check(PlanPaddle(tx.Claims,b,o,{},outputs,{true,true,true},&tx).Status==CutStatus::Replay,"exact retry returns receipt");
    auto bytes=EncodePaddle(tx); PaddlePlan restored;
    Check(DecodePaddle(bytes,1,restored) && restored.Source==b && restored.Request==o && restored.Geometry==v && restored.Claims==tx.Claims,"durable staged carve receipt");
    Check(PlanPaddle(restored.Claims,b,o,{},outputs,{true,true,true},&restored).Status==CutStatus::Replay,"reloaded receipt suppresses mint");
    auto corrupt=bytes;corrupt[0]^=1;
    Check(!DecodePaddle(corrupt,1,restored) && restored.Request==o,"corrupt save leaves prior state");
    Check(!DecodePaddle(bytes,99,restored),"wrong world rejected");
    auto changed=o;changed.Shape.Parts[0].WidthMm--;
    Check(PlanPaddle(tx.Claims,b,changed,{},outputs,{true,true,true},&tx).Status==CutStatus::Conflict,"different retry refused");
    Check(PlanPaddle(claims,b,o,stock,live,{true,true,false}).Status==CutStatus::Denied,"full shelf denied");
    std::puts("PASS Artisan AT01: paddle shape, mass, water, exact staged claim, interruption and replay");
}

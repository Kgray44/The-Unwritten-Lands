#include "../../Source/UnwrittenLands/Artisan/HistoricalCraft.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Billet b{1,10,4,4600,1000,600,1380000,200000,true,{}};
    DugoutShape d;d.Count=3;d.PaddleLengthMm=1400;d.PaddleWidthMm=200;d.PaddleDepthMm=40;d.MinWallMm=30;d.MinFloorMm=35;d.SeatMm=2300;
    d.Parts[0]={800,450,350,0,0};d.Parts[1]={3000,750,500,650,420};d.Parts[2]={800,450,350,0,0};
    auto r=AssessDugout(b,d,true);
    Check(r.Status==FitStatus::Ready,"sound hull and separately reserved paddle stock");
    Check(r.DryHull+r.DryPaddle+r.DryRemnants==b.DryGrams,"no material creation");
    Check(r.WaterHull+r.WaterPaddle+r.WaterRemnants==276000,"water accounted");
    auto deeper=d;deeper.Parts[1].HollowDepthMm=450;
    auto s=AssessDugout(b,deeper,true);
    Check(s.Status==FitStatus::Ready && s.Hull.Kg<r.Hull.Kg && s.ExteriorM3==r.ExteriorM3,"hollowing changes mass not exterior displacement");
    auto tooThin=d;tooThin.Parts[1].HollowWidthMm=740;
    Check(AssessDugout(b,tooThin,true).Status==FitStatus::DoesNotFit,"wall thickness");
    auto overlap=d;overlap.Parts[1].OuterWidthMm=900;
    Check(AssessDugout(b,overlap,true).Status==FitStatus::DoesNotFit,"reserved paddle stock not overlapped");
    auto seat=d;seat.SeatMm=50;
    Check(AssessDugout(b,seat,true).Status==FitStatus::DoesNotFit,"closed end cannot seat");
    auto wet=b;wet.MoisturePpm=98;
    auto wetHull=AssessDugout(wet,d,true);
    auto paddleStock=wetHull.PaddleBlank;paddleStock.Id=11;
    auto carved=AssessPaddle(paddleStock,DefaultPaddle(paddleStock),true);
    Check(carved.Status==FitStatus::Ready&&carved.WaterOutput+carved.WaterOffcut+carved.WaterWaste==wetHull.WaterPaddle,"nested exact water accounting");
    auto claim=Quartermaster::NewClaims(1);
    const std::array<Quartermaster::StockPiece,1> stock{{{10,4600,{},false,true}}};
    using namespace Quartermaster;
    Check(UpdateClaims(claim,{1,1,0,2,3,ClaimStep::Reserve,10,{0,4600}},stock,true)==ClaimResult::Applied,"reserve trunk");
    Check(UpdateClaims(claim,{1,2,1,2,3,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage trunk");
    const std::array<std::uint64_t,1> live{{10}};
    DugoutOrder order{{1,3,2,2,3,ClaimStep::Consume},4,11,12,13,d};
    auto planned=PlanDugout(claim,b,order,stock,live,{true,true,true});
    Check(planned.Status==CutStatus::Ready&&planned.Geometry.PaddleBlank.Id==12,"same source paddle blank output");
    const std::array<std::uint64_t,3> outputs{{11,12,13}};
    Check(PlanDugout(planned.Claims,b,order,{},outputs,{true,true,true},&planned).Status==CutStatus::Replay,"replay only");
    const auto saved=EncodeDugout(planned);DugoutPlan restored;
    Check(DecodeDugout(saved,1,restored)&&restored.Source==b&&restored.Request==order&&restored.Claims==planned.Claims,"durable exact hull+blank receipt");
    Check(PlanDugout(restored.Claims,b,order,{},outputs,{true,true,true},&restored).Status==CutStatus::Replay,"restored hull receipt suppresses duplication");
    auto corrupted=saved;corrupted[0]^=0x80;
    Check(!DecodeDugout(corrupted,1,restored)&&restored.Request==order,"invalid record retains prior");
    Check(!DecodeDugout(saved,2,restored),"cross-world image rejected");
    auto cutClaims=restored.Claims;
    const std::array<StockPiece,1> paddleOnly{{{12,1400,{},false,true}}};
    Check(UpdateClaims(cutClaims,{1,4,3,2,4,ClaimStep::Reserve,12,{0,1400}},paddleOnly,true)==ClaimResult::Applied,"reserve same-tree side blank");
    Check(UpdateClaims(cutClaims,{1,5,4,2,4,ClaimStep::Stage},paddleOnly,true)==ClaimResult::Applied,"stage exact side blank");
    auto side=planned.Geometry.PaddleBlank;
    PaddleOrder final{{1,6,5,2,4,ClaimStep::Consume},side.Revision,14,15,DefaultPaddle(side)};
    auto carvedAgain=PlanPaddle(cutClaims,side,final,paddleOnly,outputs,{true,true,true});
    Check(carvedAgain.Status==CutStatus::Ready&&carvedAgain.Geometry.DryOutput+carvedAgain.Geometry.DryOffcut+carvedAgain.Geometry.DryWaste+planned.Geometry.DryHull+planned.Geometry.DryRemnants==b.DryGrams,"from original trunk to both objects conservation");
    auto newer=carvedAgain.Claims;
    ClaimRetirement proof{1,2,3,10,{0,4600},3,99,true,true,true};
    Check(UpdateClaims(newer,{1,7,6,2,3,ClaimStep::Retire,10,{0,4600}},{},true,&proof)==ClaimResult::Applied,"retire original trunk after downstream carving");
    MaterialClaims restoredNewer;
    Check(DecodeClaims(EncodeClaims(newer),1,restoredNewer)&&restoredNewer==newer,"newer ledger saved independently");
    const std::array<std::uint64_t,4> newerOutputs{{11,13,14,15}};
    Check(ReadHistoricalCraft(planned,restoredNewer,newerOutputs,{true,true})==HistoricalCraftStatus::OutputsChanged,"historical hull remains readable after its side blank becomes a paddle");
    auto stalePlan=PlanDugout(restoredNewer,b,order,{},newerOutputs,{true,true,true},&restored);
    Check(stalePlan.Claims==newer&&stalePlan.Status!=CutStatus::Ready&&stalePlan.Status!=CutStatus::Replay,"old hull receipt cannot restore side blank or old ledger");
    Check(r.Hull.CenterM[2]>0 && r.Hull.DiagonalKgM2[1]>0,"body mass descriptors");
    std::puts("PASS Artisan AT03: hull/paddle partition, wall limits, mass and exterior geometry, seat clearance");
}

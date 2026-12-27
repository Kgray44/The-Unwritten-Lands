#include "../../Source/UnwrittenLands/Artisan/SawTransaction.h"
#include "../../Source/UnwrittenLands/Artisan/PhysicalCraftHistory.h"
#include "../../Source/UnwrittenLands/Quartermaster/WorldRecords.h"
#include "PaddleVoyage.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(int argc,char** argv){
    if(argc==3 && std::string_view(argv[1])=="read"){
        PaddleTrial::Read(argv[2]);
        return 0;
    }
    TimberStock source{1,20,4,4600,3500000000LL,1750000,350000,3,{{{0,1100,750,true},{2300,1150,800,true},{4600,1100,750,true}}}};
    SawRequest shape{1,20,4,21,22,4600,1000,600,5};
    const auto p=PlanSawStock(source,shape,true,true);
    Check(p.Valid,"measured sound blank");
    PackGraph g{1,1,4};
    const PackLimits limits{3000000,4000000,{5000,2000,2000},{5000,2000,2000}};
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[1]={2,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[2]={3,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[3]={20,1,{source.DryGrams+source.WaterGrams,source.TotalMm3/1000,{4600,1500,1400}}};
    auto claims=NewClaims(1);
    const std::array<StockPiece,1> stock{{{20,4600,{},false,true}}};
    Check(UpdateClaims(claims,{1,1,0,4,5,ClaimStep::Reserve,20,{0,4600}},stock,true)==ClaimResult::Applied,"reserve harvested trunk");
    Check(UpdateClaims(claims,{1,2,1,4,5,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage exact trunk");
    auto journey=PrepareCargo(g,42,20,2,3,true);
    auto lifted=AdvanceCargo(journey,g,{1,42,1,0,1,CargoStep::Lift},{true,true,true});
    Check(lifted.Status==CargoResult::Applied,"support by real identity");
    CargoJourney restored;
    Check(DecodeCargoJourney(EncodeCargoJourney(lifted.Journey,lifted.Graph),lifted.Graph,restored),"resume lift from durable record");
    const auto landing=AdvanceCargo(restored,lifted.Graph,{1,42,2,1,2,CargoStep::Land},{true,true,true});
    Check(landing.Status==CargoResult::Applied,"land timber at bench");
    SawTransaction order{shape,{1,3,2,4,5,ClaimStep::Consume},3,3,
        {{{21,3,{p.Blank.DryGrams+WaterGrams(p.Blank),2760000,{4600,1000,600}}},
          {22,3,{p.RemnantDry+p.RemnantWater,700000,{4600,350,350}}}}}};
    const std::array<std::uint64_t,4> live{{1,2,3,20}};
    const SawAccess yes{true,true,true,true,true};
    const auto suspended=PlanSawTransaction(claims,lifted.Graph,source,order,stock,live,yes);
    Check(suspended.Status!=CutStatus::Ready&&suspended.Graph==lifted.Graph&&suspended.Claims==claims,"cannot cut while suspended");
    auto denied=yes;denied.FreshIds=false;
    Check(PlanSawTransaction(claims,landing.Graph,source,order,stock,live,denied).Status==CutStatus::Denied,"host owns output identities");
    const std::array<StockPiece,1> mismatched{{{20,4700,{},false,true}}};
    Check(PlanSawTransaction(claims,landing.Graph,source,order,mismatched,live,yes).Status==CutStatus::Conflict,"authoritative stock length must agree");
    const auto cut=PlanSawTransaction(claims,landing.Graph,source,order,stock,live,yes);
    Check(cut.Status==CutStatus::Ready&&cut.Claims.Entries[0].Status==ClaimStatus::Consumed&&FindPack(cut.Graph,20)==MaxPackNodes,"landed log physically replaced and claim consumed");
    Check(cut.Material.Blank==p.Blank&&EvaluateGraph(landing.Graph).Gross[2]-EvaluateGraph(cut.Graph).Gross[2]==p.KerfDry+p.KerfWater,"exact measured material loss");
    Check(PlanSawTransaction(cut.Claims,cut.Graph,source,order,stock,live,yes).Status!=CutStatus::Ready,"old transaction cannot replay into newer graph");
    auto changed=order;changed.Outputs[0].Shell.MassGrams++;
    Check(PlanSawTransaction(claims,landing.Graph,source,changed,stock,live,yes).Status!=CutStatus::Ready,"output mass must match derived proposal individually");
    // Subsequent artifact uses the actual measured billet, no material grant.
    auto downstream=cut.Claims;const std::array<StockPiece,1> blank{{{21,4600,{},false,true}}};
    Check(UpdateClaims(downstream,{1,4,3,4,6,ClaimStep::Reserve,21,{0,4600}},blank,true)==ClaimResult::Applied,"reserve actual billet");
    Check(UpdateClaims(downstream,{1,5,4,4,6,ClaimStep::Stage},blank,true)==ClaimResult::Applied,"stage actual billet");
    const std::array<std::uint64_t,2> newLive{{21,22}};
    DugoutShape d;d.Count=3;d.PaddleLengthMm=1400;d.PaddleWidthMm=200;d.PaddleDepthMm=40;d.MinWallMm=30;d.MinFloorMm=35;d.SeatMm=2300;
    d.Parts[0]={800,450,350,0,0};d.Parts[1]={3000,750,500,650,420};d.Parts[2]={800,450,350,0,0};
    DugoutOrder carve{{1,6,5,4,6,ClaimStep::Consume},p.Blank.Revision,23,24,25,d};
    auto hull=PlanDugout(downstream,p.Blank,carve,blank,newLive,{true,true,true});
    Check(hull.Status==CutStatus::Ready&&hull.Geometry.DryHull+hull.Geometry.DryPaddle+hull.Geometry.DryRemnants+p.RemnantDry+p.KerfDry==source.DryGrams,"one harvested trunk to hull, paddle blank and remnants");
    Check(hull.Geometry.WaterHull+hull.Geometry.WaterPaddle+hull.Geometry.WaterRemnants+p.RemnantWater+p.KerfWater==source.WaterGrams,"water conservation across stages");
    const auto& M=hull.Geometry;
    const PackNode remains{25,3,{M.DryRemnants+M.WaterRemnants,400000,{4600,400,300}}};
    auto delivered=DeliverDugout(downstream,cut.Graph,p.Blank,carve,blank,newLive,{true,true,true},{3,4,true,true},remains);
    Check(delivered.Status==CutStatus::Ready&&FindPack(delivered.Graph,21)==MaxPackNodes&&FindPack(delivered.Graph,23)!=MaxPackNodes,"actual hull custody delivered");
    auto deniedHull=DeliverDugout(downstream,cut.Graph,p.Blank,carve,blank,newLive,{true,true,true},{3,4,true,false},remains);
    Check(deniedHull.Graph==cut.Graph&&deniedHull.Claims==downstream,"denied delivery leaves both records unchanged");
    auto next=delivered.Claims;
    const std::array<StockPiece,1> side{{{24,1400,{},false,true}}};
    Check(UpdateClaims(next,{1,7,6,4,7,ClaimStep::Reserve,24,{0,1400}},side,true)==ClaimResult::Applied,"reserve actual hull side blank");
    Check(UpdateClaims(next,{1,8,7,4,7,ClaimStep::Stage},side,true)==ClaimResult::Applied,"stage side blank");
    const std::array<std::uint64_t,4> afterHull{{22,23,24,25}};
    auto pb=M.PaddleBlank;
    PaddleOrder paddle{{1,9,8,4,7,ClaimStep::Consume},pb.Revision,26,27,DefaultPaddle(pb)};
    auto finished=DeliverPaddle(next,delivered.Graph,pb,paddle,side,afterHull,{true,true,true},{3,5,true,true});
    Check(finished.Status==CutStatus::Ready&&FindPack(finished.Graph,24)==MaxPackNodes&&FindPack(finished.Graph,26)!=MaxPackNodes,"actual paddle custody delivered beside hull");
    const auto& P=finished.Craft.Geometry;
    Check(EvaluateGraph(g).Gross[0]+EvaluateGraph(g).Gross[2]-EvaluateGraph(finished.Graph).Gross[0]-EvaluateGraph(finished.Graph).Gross[2]==
          p.KerfDry+p.KerfWater+P.DryWaste+P.WaterWaste,"forest to complete canoe and paddle mass balance");
    // Every material artifact, including multiple outputs, retains the
    // measured natural source through the actual physical transactions.
    ItemHistory trunk{1,1000,20,70,1,3000,4000,9,HistoryKind::Gathered};
    trunk.Facts={KnownMass|KnownLength|KnownMoisture,2100000,4600,200000,0};
    const std::array<OutputHistorySpec,2> sawn{{{21,1001,71,{KnownLength,0,4600,0,0}},{22,1002,72,{}}}};
    auto sawHistory=BindPhysicalCraftHistory(cut,landing.Graph,trunk,{1,500,2,3,9},sawn,true,true);
    Check(sawHistory.Ready&&sawHistory.History.Count==2,"actual sawn billet and remainder share trunk lineage");
    const std::array<OutputHistorySpec,3> carvedHist{{{23,1003,73,{}},{24,1004,71,{KnownLength,0,1400,0,0}},{25,1005,72,{}}}};
    auto hullHistory=BindPhysicalCraftHistory(delivered,cut.Graph,sawHistory.History.Events[0],{1,501,3,3,9},carvedHist,true,true);
    Check(hullHistory.Ready&&hullHistory.History.Events[1].Item==24,"hull and side blank inherit sawn source");
    const std::array<OutputHistorySpec,2> paddleHist{{{26,1006,74,{KnownLength,0,1400,0,0}},{27,1007,72,{}}}};
    auto paddleHistory=BindPhysicalCraftHistory(finished,delivered.Graph,hullHistory.History.Events[1],{1,502,4,3,9},paddleHist,true,true);
    Check(paddleHistory.Ready&&paddleHistory.History.Events[0].Parents[0]==ItemRef{24,1004},"actual paddle links exact side blank");
    const std::array<ItemHistory,3> ancestors{{trunk,sawHistory.History.Events[0],hullHistory.History.Events[1]}};
    auto forest=TraceHistory(paddleHistory.History.Events[0],ancestors,true);
    Check(forest.Status==HistoryStatus::Complete&&forest.Events.size()==4&&forest.Events[0].NaturalSource==4000&&forest.Events[2].Item==24,"final canoe paddle knows original tree and every material transformation");
    const auto trip=PaddleTrial::Travel(finished.Craft,finished.Graph,
        {ancestors[0],ancestors[1],ancestors[2],paddleHistory.History.Events[0],paddleHistory.History.Events[1]});
    if(argc==3 && std::string_view(argv[1])=="write") PaddleTrial::Write(trip,argv[2]);
    auto wrong=paddleHist;wrong[0].Item=27;
    Check(!BindPhysicalCraftHistory(finished,delivered.Graph,hullHistory.History.Events[1],{1,502,4,3,9},wrong,true,true).Ready,"invalid lineage prevents joint physical commit");
    PackGraph reload;MaterialClaims ledger;
    Check(DecodePackGraph(EncodePackGraph(finished.Graph),1,reload)&&reload==finished.Graph&&DecodeClaims(EncodeClaims(finished.Claims),1,ledger)&&ledger==finished.Claims,"final custody and claims reload");
    std::puts("PASS Artisan forest-to-bench journey: persisted lift, landing, atomic sawing, actual billet to hull and paddle");
}

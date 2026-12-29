// Included once by FirstLight.cpp so the offline and runtime models
// compile the same owner calls without adding them to every header.
#include "../Artisan/PhysicalCraftHistory.h"
#include "../Artisan/TimberTransport.h"
#include "../Keystone/Measurements.h"
namespace Aether {
namespace Yard {
using namespace Quartermaster;
using namespace Artisan;
constexpr Id Log=810,Blank=811,Slabs=812,Hull=813,Side=814,Chips=815,Blade=816,Strip=817;
constexpr Id Bank=801,Hook=802,Rack=803,Frame=804,Kit=805;
static TimberStock measured(Id world){
    // Tests/Artisan/ForestToBench.cpp. Detached timber, no standing grant.
    return {world,Log,4,4600,3500000000LL,1750000,350000,3,
        {{{0,1100,750,true},{2300,1150,800,true},{4600,1100,750,true}}}};
}
static Id wet(const Custody& s,Id item){
    auto i=FindPack(s.graph,item);
    return i<MaxPackNodes?Id(s.graph.Nodes[i].Shell.MassGrams):0;
}
static auto pieces(Id item,int length){
    return std::array<StockPiece,1>{{{item,length,{},false,true}}};
}
static bool reserve(MaterialClaims& claims,Id item,int length,Id token){
    const auto stock=pieces(item,length);
    auto apply=[&](ClaimStep step){
        ClaimOrder order{claims.World,claims.Revision+1,claims.Revision,809,token,step};
        if(step==ClaimStep::Reserve){order.Piece=item;order.Part={0,length};}
        return UpdateClaims(claims,order,stock,true)==ClaimResult::Applied;
    };
    return apply(ClaimStep::Reserve)&&apply(ClaimStep::Stage);
}
static DugoutShape lines(bool stout){
    DugoutShape d;
    d.Count=3;d.PaddleLengthMm=1400;d.PaddleWidthMm=200;d.PaddleDepthMm=40;
    d.MinWallMm=20;d.MinFloorMm=25;d.SeatMm=2300;
    d.Parts[0]=d.Parts[2]={100,450,300,0,0};
    d.Parts[1]={4400,750,300,stout?690:710,stout?265:275};
    return d;
}
}
bool Slipway::action(std::string_view c){
    return c=="loft log"||LiftShop::action(c)||c=="survey log"||c=="sling log"||c=="return log"||c=="land log"||
        c=="saw billet"||c=="carve light"||c=="carve stout"||c=="shape rudder"||
        c=="rig hull"||c=="ridge hull"||c=="pack hull"||c=="haul home"||c=="reset catches";
}
bool Slipway::make(const std::string& c,Custody& stock,Id seed){
    using namespace Yard;
    auto& g=stock.graph;
    const auto world=g.World;
    auto source=measured(world);
    if(LiftShop::action(c))return shop.work(c,stock);
    if((c=="survey log"||c=="loft log")&&step==Empty){
        if(!world||g.Count+10>g.Nodes.size()||
           Keystone::ReadLength(source.LengthMm,Keystone::Unit::Millimetres)!=4600000)return false;
        const PackLimits pad{3000000,5000000,{5000,2000,2000},{5000,2000,2000}};
        for(Id root:{Bank,Hook,Rack,Frame})g.Nodes[g.Count++]={root,0,{1000,1000,{100,100,100}},pad,true};
        if(c=="loft log"){if(!shop.open(stock,seed))return false;}
        else g.Nodes[g.Count++]={Kit,Rack,{12000,50000,{1500,500,200}}};
        g.Nodes[g.Count++]={Log,Bank,{source.DryGrams+source.WaterGrams,source.TotalMm3/1000,{4600,1500,1400}}};
        ++g.Revision;
        claims=NewClaims(world);step=Surveyed;
        return ValidateGraph(g)==PackResult::Ready;
    }
    if((step==Surveyed&&c=="sling log")||(step==Sling&&(c=="return log"||c=="land log"))){
        const bool lift=step==Surveyed;
        if(lift)journey=PrepareCargo(g,90000+g.Revision,Log,Hook,Rack,true);
        const auto op=lift?CargoStep::Lift:c=="return log"?CargoStep::Return:CargoStep::Land;
        auto transfer=AdvanceCargo(journey,g,{world,journey.Id,journey.Revision+1,journey.Revision,g.Revision,op},{true,true,true});
        if(transfer.Status!=CargoResult::Applied)return false;
        if(lift){
            // Yard gantry rated to 22 kN. Manual capstan with passive catch.
            if(wet(stock,Log)*.00981>22000.)return false;
            handlingJ+=wet(stock,Log)*.00981*.1;
        }
        journey=transfer.Journey;g=transfer.Graph;
        step=lift?Sling:op==CargoStep::Return?Surveyed:Bench;
        if(step==Bench){
            provenance[0]={world,80000,Log,70,1,Bank,channel(seed,world,Log),9,HistoryKind::Gathered};
            provenance[0].Facts={KnownMass|KnownLength|KnownMoisture,wet(stock,Log),4600,200000,0};
            return ValidItemHistory(provenance[0]);
        }
        return true;
    }
    if(step<Bench||step>=Ready)return false;
    std::vector<Id> live;
    for(size_t i=0;i<g.Count;++i)live.push_back(g.Nodes[i].Id);
    const SawRequest saw{world,Log,4,Blank,Slabs,4600,1000,600,5};
    const auto material=PlanSawStock(source,saw,true,true);
    if(!material.Valid)return false;
    const auto& b=material.Blank;
    auto commit=[&](const auto& plan,int prior,int first,Id seq,const auto& outputs){
        auto binding=BindPhysicalCraftHistory(plan,g,provenance[prior],
            {world,81000+seq,seq,Rack,9},outputs,true,true);
        if(!binding.Ready||binding.History.Count!=outputs.size())return false;
        for(size_t i=0;i<outputs.size();++i)provenance[first+i]=binding.History.Events[i];
        claims=plan.Claims;g=plan.Graph;return true;
    };
    if(step==Bench&&c=="saw billet"&&reserve(claims,Log,4600,1)){
        SawTransaction order{saw,{world,3,2,809,1,ClaimStep::Consume},Rack,g.Revision,
            {{{Blank,Rack,{b.DryGrams+WaterGrams(b),2760000,{4600,1000,600}}},
              {Slabs,Rack,{material.RemnantDry+material.RemnantWater,700000,{4600,350,350}}}}}};
        auto cut=PlanSawTransaction(claims,g,source,order,pieces(Log,4600),live,{true,true,true,true,true});
        const std::array<OutputHistorySpec,2> outputs{{{Blank,80001,71,{KnownLength,0,4600,0,0}},{Slabs,80002,72,{}}}};
        if(!commit(cut,0,1,2,outputs))return false;
        sawLoss=material.KerfDry+material.KerfWater;step=Sawn;return true;
    }
    if(step==Sawn&&(c=="carve light"||c=="carve stout")&&reserve(claims,Blank,4600,2)){
        DugoutOrder carve{{world,6,5,809,2,ClaimStep::Consume},b.Revision,Hull,Side,Chips,lines(c=="carve stout")};
        const auto m=AssessDugout(b,carve.Shape,true);
        const PackNode remains{Chips,Rack,{m.DryRemnants+m.WaterRemnants,1800000,{4600,1000,600}}};
        auto body=DeliverDugout(claims,g,b,carve,pieces(Blank,4600),live,{true,true,true},{Rack,g.Revision,true,true},remains);
        const std::array<OutputHistorySpec,3> outputs{{{Hull,80003,73,{}},{Side,80004,71,{KnownLength,0,1400,0,0}},{Chips,80005,72,{}}}};
        if(!commit(body,1,3,3,outputs))return false;
        stout=c=="carve stout";yawInertia=m.Hull.DiagonalKgM2[2];
        step=Carved;return true;
    }
    if(step==Carved&&c=="shape rudder"&&reserve(claims,Side,1400,3)){
        auto side=AssessDugout(b,lines(stout),true).PaddleBlank;
        side.Id=Side;side.Revision=1;
        PaddleOrder shape{{world,9,8,809,3,ClaimStep::Consume},1,Blade,Strip,DefaultPaddle(side)};
        auto blade=DeliverPaddle(claims,g,side,shape,pieces(Side,1400),live,{true,true,true},{Rack,g.Revision,true,true});
        const std::array<OutputHistorySpec,2> outputs{{{Blade,80006,74,{}},{Strip,80007,72,{}}}};
        if(!commit(blade,4,6,4,outputs))return false;
        bladeLoss=blade.Transform.WasteGrams;step=Ready;return true;
    }
    return false;
}
double Slipway::kilograms(const Custody& s)const{
    const auto mass=Yard::wet(s,Yard::Kit)+Quartermaster::LoadOf(s.graph,Yard::Kit).Contents.MassGrams;
    return (Yard::wet(s,Yard::Hull)+Yard::wet(s,Yard::Blade)+mass)*.001;
}
bool Slipway::intact(const Custody& s)const{
    using namespace Yard;
    if(step==Empty)return !shop.active();
    if(!ValidClaims(claims)||claims.World!=s.graph.World||ValidateGraph(s.graph)!=PackResult::Ready)return false;
    Id grams=sawLoss+bladeLoss;
    for(Id id=Log;id<=Strip;++id)grams+=wet(s,id);
    if(grams!=2100000||!shop.intact(s))return false;
    if(shop.active()){if(step==Mounted&&!shop.proved)return false;}
    else if(wet(s,Kit)!=12000)return false;
    if(s.parent(Kit)!=(step==Mounted?Frame:Rack))return false;
    if(step<=Bench){
        if(wet(s,Log)!=2100000||s.parent(Log)!=(step==Surveyed?Bank:step==Sling?Hook:Rack))return false;
        return step==Surveyed||ValidCargo(journey,s.graph);
    }
    if(s.parent(Log)||s.parent(Slabs)!=Rack||!ValidItemHistory(provenance[0]))return false;
    if(step==Sawn)return wet(s,Blank)==1656000&&s.parent(Blank)==Rack;
    if(s.parent(Blank)||s.parent(Chips)!=Rack||!ValidItemHistory(provenance[3]))return false;
    if(step==Carved)return s.parent(Hull)==Rack&&s.parent(Side)==Rack;
    if(s.parent(Side)||s.parent(Strip)!=Rack||claims.Revision!=9)return false;
    for(int i:{3,6}){
        const auto& entry=provenance[i];
        if(!(entry.Facts.Known&KnownMass)||entry.Facts.MassGrams!=wet(s,entry.Item))return false;
    }
    for(Id id:{Hull,Blade,Kit})if(s.parent(id)!=(step==Mounted?Frame:Rack))return false;
    return TraceOrigins(provenance[6],{provenance.data(),6},true).Status==HistoryStatus::Complete&&
        TraceOrigins(provenance[3],{provenance.data(),3},true).Status==HistoryStatus::Complete;
}
std::string Slipway::report(const Custody& s)const{
    std::ostringstream out;
    out<<"Yard | "<<std::array{"survey log","sling log","land log or return log","saw billet",
        "carve light or carve stout","shape rudder","rig hull or ridge hull","airframe fitted"}[step];
    if(step>=Surveyed)out<<" | #810 4600 mm, 2100 kg wet input, 22 kN gantry";
    if(step>=Sawn)out<<" | kerf "<<sawLoss<<" g";
    if(step==Sawn)out<<" | light for passengers, stout for thicker walls";
    if(step>=Carved)out<<" | #813 hull "<<Yard::wet(s,Yard::Hull)<<" g";
    if(step>=Ready)out<<" | blade "<<Yard::wet(s,Yard::Blade)<<" g, waste "<<bladeLoss<<" g | "<<kilograms(s)<<" kg with kit";
    if(step>=Ready)out<<" | rack remnants "<<Yard::wet(s,Yard::Slabs)+Yard::wet(s,Yard::Chips)+Yard::wet(s,Yard::Strip)<<" g";
    if(check)out<<" | reset catches before boarding";
    out<<" | manual work "<<handlingJ<<" J";
    if(shop.active())out<<" | "<<shop.report();
    return out.str();
}
}

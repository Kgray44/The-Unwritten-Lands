#pragma once
#include "Echoes/Drive.h"
#include "Artisan/SawTransaction.h"
#include "Hydrology/ShaftPort.h"
#include <numbers>

namespace Works
{
namespace Q=Quartermaster;
namespace E=Echoes;
using namespace Confluence::PortV1;

inline E::Receipt FitCoupling(const E::Visit& View)
{
    const E::Isolation Safe{true,true,true,true};
    REQUIRE(E::CanPropose(View,Safe));
    REQUIRE(!E::CanPropose(View,{false,true,true,true}));
    REQUIRE(!E::CanPropose(View,{true,false,true,true}));
    REQUIRE(!E::CanPropose(View,{true,true,true,false}));
    Q::MemberStack Stock{91,92,1,71,2};
    Stock.Members[0]={{200,2000}};
    Stock.Members[1]={{201,2001}};
    Q::InstalledSet Set{91,E::Mill.Machinery,1};
    const Q::ItemHistory Mark{91,2000,200,71,1,15,2010,8,Q::HistoryKind::Gathered};
    const auto Pick=Q::PickMembers(Stock,{&Mark.Item,1},true);
    const Q::InstallationOrder Order{91,502,1,1,13,2002,5,15,8};
    const Q::InstallationAccess Allow{true,true,true,true};
    REQUIRE(Q::InstallMember(Stock,Set,Pick,Mark,Order,{}).Status==Q::PackResult::Denied);
    const E::CouplingIntent Request{500,6,781,{200,2000},Order};
    auto Stage=[&](const E::CouplingIntent& I,Q::InstallationAccess Access,E::Isolation State)
    {
        return E::StageCoupling(E::Mill,View,I,Stock,Set,Mark,Access,State);
    };
    REQUIRE(!Stage(Request,{},Safe) && !Stage(Request,Allow,{false,true,true,true}));
    auto Wrong=Request; Wrong.Order.Slot=12;
    REQUIRE(!Stage(Wrong,Allow,Safe));
    Wrong=Request; Wrong.Selected.History++;
    REQUIRE(!Stage(Wrong,Allow,Safe));
    Wrong=Request; Wrong.SiteVersion++;
    REQUIRE(!Stage(Wrong,Allow,Safe));
    Wrong=Request; Wrong.Order.AssemblyRevision++;
    REQUIRE(!Stage(Wrong,Allow,Safe));
    const auto Candidate=Stage(Request,Allow,Safe);
    REQUIRE(Candidate && Stock.Count==2 && Set.Count==0);
    const auto& Receipt=*Candidate;
    REQUIRE(Q::ValidInstallationReceipt(Receipt) && Receipt.Stack.Count==1 &&
            Receipt.Stack.Members[0].Ref.Item==201 && Receipt.Assembly.Count==1);
    REQUIRE(Q::InstallMember(Receipt.Stack,Receipt.Assembly,Pick,Mark,Order,Allow).Status==Q::PackResult::Stale);
    return Receipt;
}

inline void Remove(const E::Receipt& R)
{
    const Q::InstallationOrder Order{91,502,2,2,13,2003,6,15,8};
    const auto P=Q::RemoveMember(R.Stack,R.Assembly,R.Event,Order,{true,true,true,true});
    const auto Taken=Q::MakeInstallationReceipt(P,Order,782,true);
    const auto Slot=E::ReadChange(E::Mill,502,13,Taken);
    REQUIRE(Slot && Slot->State==E::Origin::Removed && Taken.Stack.Count==2 && !Taken.Assembly.Count);
    REQUIRE(Q::ReadInstallationReceipt(R,Taken.Stack,Taken.Assembly,true,true)==Q::InstallationReadback::Historical);
}

struct Batch
{
    // Fixture dimensions and load only. No game definition or conversion.
    Artisan::TimberStock Log{91,320,4,2000,40000000,20000,4000,2,
        {{{0,160,110,true},{2000,160,110,true}}}};
    Artisan::SawRequest Shape{91,320,4,321,322,2000,120,80,5};
    Q::PackGraph Graph{91,1,2};
    Q::MaterialClaims Claims=Q::NewClaims(91);
    std::array<Q::StockPiece,1> Stock{{{320,2000,{},false,true}}};
    std::array<E::Key,2> Live{310,320};
    Artisan::SawTransaction Order;

    Batch()
    {
        const Q::PackLimits Bin{50000,50000,{2200,300,300},{2200,300,300}};
        Graph.Nodes[0]={310,0,{1000,1000,{100,100,100}},Bin,true};
        Graph.Nodes[1]={320,310,{24000,40000,{2000,200,140}}};
        const auto P=Artisan::PlanSawStock(Log,Shape,true,true);
        REQUIRE(P.Valid);
        Order={Shape,{91,3,2,8,783,Q::ClaimStep::Consume},310,1,
            {{{321,310,{P.Blank.DryGrams+Artisan::WaterGrams(P.Blank),19200,{2000,120,80}}},
              {322,310,{P.RemnantDry+P.RemnantWater,16600,{2000,100,100}}}}}};
    }
    void Stage()
    {
        REQUIRE(Q::UpdateClaims(Claims,{91,1,0,8,783,Q::ClaimStep::Reserve,320,{0,2000}},Stock,true)==Q::ClaimResult::Applied);
        REQUIRE(Q::UpdateClaims(Claims,{91,2,1,8,783,Q::ClaimStep::Stage},Stock,true)==Q::ClaimResult::Applied);
    }
    auto Plan(bool Space=true) const
    {
        return Artisan::PlanSawTransaction(Claims,Graph,Log,Order,Stock,Live,{true,true,Space,true,true});
    }
};

struct Outlet
{
    FGuid World{42,42,42,42};
    FStore Feed{World,{60},0,1000000000,2000000000,2.,10.};
    FStore Tail{World,{61},0,0,2000000000,0.,10.};
    FShaftPort Port{Feed,Tail};
    uint64 Tick=0;
    FRequest Gate(double Opening) const
    {
        return {World,Feed.Id,Tail.Id,Feed.Revision,Tail.Revision,.5,.015*Opening,.015,0.,.5};
    }
};

// One already loaded interval on the saw branch. Calibrated travel is supplied
// by a rig here. No claim about free acceleration or actual cutting resistance.
inline void Run(const E::Visit& V,Batch& B,Outlet& O)
{
    using namespace Ingenuity;
    const std::array Axles{ShaftSpec{10,2.},ShaftSpec{11,1.},ShaftSpec{12,1.}};
    auto Edges=std::array{ShaftLink{10,11,Coupling::Clutch},ShaftLink{11,12,Coupling::Gear,40,20,.9}};
    const Transmission Train(Axles,Edges);
    Edges[0].Engaged=false;
    const Transmission Disconnected(Axles,Edges);
    REQUIRE(Train.Valid() && Train.Ratio(12)==-2. && Disconnected.Valid() && !Disconnected.Connected(12));
    B.Stage();
    REQUIRE(!B.Plan(false).Material.Valid);
    const auto Live=B.Live;
    B.Live[1]=999;
    REQUIRE(B.Plan().Status==Q::CutStatus::Unavailable);
    B.Live=Live;
    FReceipt Flow{};
    auto Open=[&](double Amount)
    {
        const auto R=O.Gate(Amount);
        auto W=O.Port.Advance(++O.Tick,O.Feed,O.Tail,R);
        REQUIRE(W.IsSet() && !O.Port.Advance(O.Tick,O.Feed,O.Tail,R).IsSet());
        REQUIRE(O.Feed.VolumeUL+O.Tail.VolumeUL==1000000000);
        Flow=W.GetValue();
        return Flow;
    };
    auto Load=[&](const Transmission& T,double Angle,E::Key Op=781)
    {
        return E::SawWork(V,T,{Op,O.Tick,12,Angle,25.},O.Port,O.Feed,O.Tail,Flow);
    };
    REQUIRE(!Open(0.).SignedUL && !Load(Train,.5).Valid);
    const auto Jam=Open(.25);
    REQUIRE(Jam.SignedUL>0 && !Load(Train,0.).Valid && !Load(Train,.5).Valid);
    REQUIRE(O.Port.RemainingJ(O.Tick)==Jam.AvailableJ);
    REQUIRE(Open(.5).SignedUL>0 && !Load(Disconnected,.5).Valid && !Load(Train,.5,780).Valid);
    REQUIRE(B.Graph.Revision==1 && B.Claims.Revision==2);
    const auto Staged=B.Plan();
    REQUIRE(Staged.Status==Q::CutStatus::Ready);
    const auto W=Open(1.);
    Flow.SignedUL=-W.SignedUL;
    REQUIRE(!Load(Train,1.).Valid);
    Flow=W; --Flow.RevisionB;
    REQUIRE(!Load(Train,1.).Valid && O.Port.RemainingJ(O.Tick)==W.AvailableJ);
    Flow=W;
    const auto Worked=Load(Train,1.);
    if (V.Coupling.State!=E::Origin::Installed)
    {
        REQUIRE(!Worked.Valid && O.Port.RemainingJ(O.Tick)==W.AvailableJ);
        return;
    }
    REQUIRE(Worked.Valid && std::abs(Worked.UsefulJ-50.)<1e-8 && !Load(Train,.1).Valid);
    const auto Left=O.Port.RemainingJ(O.Tick);
    REQUIRE(std::abs(W.AvailableJ-Worked.UsefulJ-Worked.LossJ-Left)<1.e-8);
    B.Graph=Staged.Graph; B.Claims=Staged.Claims;
    REQUIRE(B.Plan().Status!=Q::CutStatus::Ready && B.Claims.Entries[0].Status==Q::ClaimStatus::Consumed);
    REQUIRE(Q::FindPack(B.Graph,320)==Q::MaxPackNodes && Q::FindPack(B.Graph,321)<B.Graph.Count);
    REQUIRE(!Open(0.).SignedUL && !Load(Train,.5).Valid);
    const auto& P=Staged.Material;
    std::printf("saw: %.6f m3/s, %.6f m, available %.6f J, shaft %.6f J, useful %.6f J, loss %.6f J, bypass %.6f J; "
        "tail %lld uL; 24000 g -> %lld blank + %lld remnant + %lld kerf\n",
        W.SignedM3s,W.NetHeadM,W.AvailableJ,Worked.InputJ,Worked.UsefulJ,Worked.LossJ,Left,
        O.Tail.VolumeUL,P.Blank.DryGrams+Artisan::WaterGrams(P.Blank),P.RemnantDry+P.RemnantWater,P.KerfDry+P.KerfWater);
}

inline void ReferenceOnly()
{
    constexpr double Water=.08*10., Power=1000.*9.81*.08*2.*.5;
    const double Torque=Power/(12.*2.*std::numbers::pi/60.);
    REQUIRE(Water==.8 && std::abs(Power*10.-7848.)<1.e-9 && std::abs(Torque-624.5)<.1);
    std::printf("reference only: %.0f L, %.1f W, %.1f Nm, %.0f J\n",Water*1000.,Power,Torque,Power*10.);
}
}

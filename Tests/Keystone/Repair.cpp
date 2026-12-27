// Specialist check against the pinned owner returns.
// Input is the real output of Tests/Artisan/Willowbend.cpp write.
#include "Samples.h"
#include "Keystone/Mill.h"
#include "Artisan/BeamReceipt.h"
#include "Quartermaster/BeamDelivery.h"
#include "Echoes/Willowbend.h"
#include "Architect/Beam.h"
#include "Fellowship/Visit.h"
#include "Continuum/Repair.h"
#include <fstream>

using namespace Samples;
namespace Q=Quartermaster;
namespace A=Architect;

int main(int argc, char** argv)
{
    KS_REQUIRE(argc==2);
    std::ifstream input(argv[1],std::ios::binary);
    Artisan::BeamRecord bytes{};
    KS_REQUIRE(input.read(reinterpret_cast<char*>(bytes.data()),bytes.size()));
    Artisan::BeamReceipt cut;
    KS_REQUIRE(Artisan::DecodeBeam(bytes,91,cut) && cut.Intent.Operation==778);
    KS_REQUIRE(cut.Survey.Origin==Origin() && cut.Product==Sawn(Prepared,1001) && cut.Spare==Sawn(Offcut,1002));
    const auto& ref=Echoes::Willowbend;
    const Q::BeamBay bay{ref.World,4,ref.Site,ref.SiteVersion,ref.Assembly,ref.Slot,ref.Neighbor,
        14,ref.SiteTile,90,7,8,MillStock.Code,MillStock.Revision};
    Q::MemberStack rack{91,89,1,70,2}, stock{91,90,7,70,2};
    rack.Members[0]={{cut.Product.Item,cut.Product.History}};
    rack.Members[1]={{cut.Spare.Item,cut.Spare.History}};
    stock.Members[0]={{101,1010}};
    stock.Members[1]={{102,1020}};
    const Q::InstalledSet frame{91,501,4};
    const Q::BeamOffer offer{bay,779,89,1,7,rack.Members[0].Ref};
    Q::BeamDelivery delivered;
    KS_REQUIRE(Q::StageBeamDelivery(bay,rack,stock,frame,cut.Product,offer,
        {7,8,true,true,true,true,true},1003,3,delivered)==Q::Result::Applied);
    const A::Survey survey{91,4,500,6,501,11,12,14,15,90,7,8,70,3,8,4,1,1,{100,1003},{3240,80,80},
        {{1500,1620,0,100,2600},{1500,1620,0,100,2600},80,60,100,100},
        {{0,0,500},0},0,1,{40},{41},{42}};
    const auto check=[&](const A::Survey& seen,const Specimen& part) {
        if (!ref.Matches(seen)) return Fit::Stale;
        return FitDelivered(cut,delivered,seen,part,frame,true,true);
    };
    KS_REQUIRE(check(survey,Prepared)==Fit::Within);
    KS_REQUIRE(FitDelivered(cut,delivered,survey,Prepared,frame,true,false)==Fit::Unavailable);
    auto changed=survey; ++changed.SpecimenRevision;
    KS_REQUIRE(check(changed,Prepared)==Fit::Stale);
    changed=survey; ++changed.Neighbor;
    KS_REQUIRE(check(changed,Prepared)==Fit::Stale);
    changed=survey; ++changed.Delivered.History;
    KS_REQUIRE(check(changed,Prepared)==Fit::Stale);
    changed=survey; ++changed.DefinitionVersion;
    KS_REQUIRE(check(changed,Prepared)==Fit::Stale);
    changed=survey; --changed.Stock.Width;
    KS_REQUIRE(check(changed,Prepared)==Fit::Stale);
    auto miss=Prepared; miss.Dimensions.Width=80551;
    KS_REQUIRE(check(survey,miss)==Fit::Outside);
    miss.Dimensions.Width=80450;
    KS_REQUIRE(check(survey,miss)==Fit::Measure); // do not truncate into whole-mm Survey
    auto forged=cut; forged.Yield.Waste.Dry++;
    KS_REQUIRE(FitDelivered(forged,delivered,survey,Prepared,frame,true,true)==Fit::Invalid);
    const auto preview=[&](int shift) {
        return A::Inspect({survey,{survey.Stock,0,shift,0}},survey,9,[](auto){return HomeSpan::Block::Clear;});
    };
    const auto exact=preview(0), shortSeat=preview(41);
    KS_REQUIRE(exact.Fit.Ready() && exact.Fit.Left.Along==120 && exact.Fit.Right.Along==120);
    KS_REQUIRE(shortSeat.Fit.Reason==HomeSpan::Block::Right && shortSeat.Fit.Right.Along==79);
    std::puts("PASS Echoes 500/11: cut 778 -> transfer 779 -> 120/120 mm, right 79 < 80 mm refused, false history and loss refused");

    // One synthetic host generation and an authenticated builder fixture.
    // Reuse this exact delivered member, fit decision and installation receipt.
    namespace F=Fellowship;
    namespace C=Continuum;
    F::Visit visitor(10,8);
    const F::Descriptor host{{{42,42,42,42},1,300},91,1,700,4,1};
    const F::Link link{10,1,8}, reconnect{10,2,8};
    F::Grant grant{91,8,4,500,true,true,false,true,true};
    const auto join=[&](F::Link who,const F::Descriptor& world) {
        KS_REQUIRE(visitor.Begin(who,world,grant,1,10)==F::Admission::Waiting);
        KS_REQUIRE(visitor.Finish(who,world,world,grant,2,true)==F::Admission::Ready);
    };
    join(link,host);
    const bool allowed=visitor.Allows(link,host,grant,F::Right::Fit,bay.Site);
    const bool compatible=FitDelivered(cut,delivered,survey,Prepared,frame,true,allowed)==Fit::Within;
    auto claims=cut.Cut.Claims;
    Q::BeamHold hold;
    const Q::BeamFit command{bay,780,8,8,4,claims.Revision,survey.Delivered};
    const Q::StockPiece timber{Prepared.Item,survey.Stock.Length,{},false,true};
    KS_REQUIRE(Q::ReserveBeam(claims,hold,bay,command,delivered.Stock,frame,delivered.Delivered,
        timber,link.Actor,10,30,allowed)==Q::Result::Applied);
    Q::BeamInstallation installed;
    KS_REQUIRE(Q::StageBeamInstall(bay,hold,command,claims,timber,delivered.Rack,delivered.Stock,frame,
        delivered.Delivered,{91,501,4,8,11,1004,4,15,8},{allowed,true,compatible && exact.Fit.Ready(),true},
        11,installed)==Q::Result::Applied);
    const auto& receipt=installed.Receipt;
    C::Repair mill{};
    mill.Site={91,4,500,6,501,11,12,14,15,90,7,8,70,3,{40},{41},{42},0,1};
    mill.Source=cut.Survey.Origin; mill.Shaped=cut.Product; mill.Offcut=cut.Spare;
    mill.LossGrams=cut.Yield.Waste.Total(); mill.Delivered=delivered.Delivered;
    mill.Stock=receipt.Stack; mill.Installed=receipt.Assembly; mill.Event=receipt.Event;
    mill.Accepted={780,4,8,100,1003,8,{43},{74}};
    KS_REQUIRE(ref.Matches(mill.Site) && C::Consistent(mill) && mill.Receipt()==receipt);
    KS_REQUIRE(visitor.End(link,[](auto){}));
    auto next=host;
    ++next.Generation;
    join(reconnect,next);
    const auto rejoin=[&](F::Link who) {
        return C::Rejoin(mill,mill.Site,mill.Accepted,visitor.Allows(who,next,grant,F::Right::Observe,ref.Site));
    };
    KS_REQUIRE(rejoin(link).Status==C::Result::Denied);
    const auto reply=rejoin(reconnect);
    KS_REQUIRE(reply.Status==C::Result::Replay && reply.Operation==780 && reply.Item==Prepared.Item &&
        reply.Event==1004 && reply.Remaining==2);
    grant.Observe=false;
    KS_REQUIRE(rejoin(reconnect).Status==C::Result::Denied && mill.Receipt()==receipt);
    std::puts("PASS Fellowship links: original stale, rejoin reads receipt 780, revoked guest refused, no reinstallation");
}

#include "../../Source/UnwrittenLands/Artisan/BeamStudy.h"
#include "../../Source/UnwrittenLands/Artisan/BankGather.h"
#include "../../Source/UnwrittenLands/Artisan/BasketWeave.h"
#include "../../Source/UnwrittenLands/Integration/MaterialPractice.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

#ifdef ARTISAN_TEST_NEIGHBORS
#include "Quartermaster/BeamDelivery.h"
#include "Continuum/Repair.h"
#include "Keystone/Adapters.h"
#include "Architect/Repair.h"
#include "Echoes/Willowbend.h"
#include "Samples.h"
#endif

namespace Q=Quartermaster;
using namespace Artisan;
#define CHECK(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"%d: %s\n",__LINE__,#__VA_ARGS__); std::exit(1); } } while(false)

// Explicit owner fixture. No built-in world stock, source IDs or definitions.
static BeamAuthority Survey()
{
    BeamAuthority A;
    A.Survey.Wood={91,95,1,3780,80,80,11200,250000,true,{},2800};
    A.Survey.Origin={91,1000,95,69,1,14,1020,7,Q::HistoryKind::Gathered};
    A.Survey.Origin.Facts={Q::KnownMass|Q::KnownLength|Q::KnownMoisture|Q::KnownCondition,14000,3780,250000,930000};
    A.Survey.DefinitionRevision=3;
    A.Survey.ConditionPpm=930000;
    A.Survey.HeadLoss=50; // checked end
    A.Pattern={620,1,69,70,70,3,3240,80,80,4,250000,850000,1};
    A.Focus={14,7,{true,true,true},true};
    A.Rules=4; A.Assembly=501; A.Neighbor=12;
    A.Site=500; A.SiteRevision=6; A.Bay=11; A.EventSequence=2;
    A.Consume={91,3,2,500,42,Q::ClaimStep::Consume};
    A.Product={100,1001}; A.Spare={103,1002};
    A.HandsFree=A.LocalSupport=A.FreshIds=true;
    return A;
}

struct BankCheckpoint
{
    Q::PackGraph Graph{};
    Q::ItemHistory Stone{};
    std::array<std::uint8_t,2> Retired{};
};
static Q::PackGraph Landing(const BeamAuthority& A,BankCheckpoint& Bank)
{
    const Q::PackLimits Limits{50000,100000,{4000,300,300},{4000,300,300}};
    Q::PackGraph G{91,1,5};
    G.Nodes[4]={15,0,{1,1,{1,1,1}},Limits,true};
    G.Nodes[0]={13,0,{1,1,{1,1,1}},Limits,true};
    G.Nodes[1]={14,0,{1,1,{1,1,1}},Limits,true};
    G.Nodes[2]={95,13,{14000,24192,{3780,80,80}}};
    G.Nodes[3]={96,13,{850,320,{120,70,45}}};
    LooseSource Timber{91,1020,1,13,95,69,Family::Timber};
    LooseSource Stone{91,1021,1,13,96,64,Family::Stone};
    Q::ItemHistory Rock{91,1050,96,64,1,14,1021,7,Q::HistoryKind::Gathered};
    Rock.Facts={Q::KnownMass,850};
    GatherFocus F{7,14,true,true,true,true,true};
    CHECK(InspectSource(Timber,F,G)==GatherCue::Timber && InspectSource(Stone,F,G)==GatherCue::Stone);
    F.HandsFree=false;
    CHECK(InspectSource(Timber,F,G)==GatherCue::Hands);
    F.HandsFree=true;
    const auto Gather=[&](LooseSource& S,const Q::ItemHistory& H,std::uint64_t Action) {
        const GatherIntent I{S,G.Revision,Action,7,14};
        const auto Publish=[&](const GatherIntent& Seen,const Q::PackGraph& Next,const Q::ItemHistory& Event) {
            CHECK(Event==H && Seen.Seen==S);
            S.Retired=true;
            G=Next;
            return true;
        };
        auto Wrong=H;
        ++Wrong.NaturalSource;
        CHECK(!CollectLoose(I,S,F,G,Wrong,Publish));
        CHECK(CollectLoose(I,S,F,G,H,Publish));
        CHECK(!CollectLoose(I,S,F,G,H,Publish));
    };
#ifdef ARTISAN_TEST_NEIGHBORS
    CHECK(Keystone::CheckInventory(Samples::LooseStone,Rock)==Keystone::Check::Ready);
#endif
    Gather(Timber,A.Survey.Origin,776);
    CHECK(InspectSource(Stone,F,G)==GatherCue::Stone);
    Gather(Stone,Rock,777);
    CHECK(InspectSource(Timber,F,G)==GatherCue::Taken && InspectSource(Stone,F,G)==GatherCue::Taken);
    CHECK(G.Revision==3 && G.Nodes[2].Parent==14 && G.Nodes[3].Parent==14);
    Bank.Stone=Rock;
    Bank.Retired={std::uint8_t(Timber.Retired),std::uint8_t(Stone.Retired)};
    return G;
}

// The short remainder is real length stock, even below the 500 mm billet
// limit. Exercise Quartermaster's own selector and reservation on a copy.
static void CheckRack(const BeamReceipt& R,const Q::PackGraph& G,Q::MemberStack Rack,Q::MaterialClaims Claims)
{
    const Q::StockPiece Stock{103,486,{},false,true};
    const auto Find=[&](std::int64_t Need){
        return FindRackOffcut(R,Rack,G,Stock,Claims,Claims.Revision,Need);
    };
    const auto All=Find(486);
    CHECK(All.Choice.Status==Q::Selection::Found && All.Choice.Piece==103 &&
        All.Choice.Hold==Q::Segment{0,486} && All.LongestMm==486 && All.FreeMm==486);
    CHECK(Find(487).Choice.Status==Q::Selection::Unavailable);
    CHECK(FindRackOffcut(R,Rack,G,Stock,Claims,Claims.Revision+1,1).Choice.Status==Q::Selection::Invalid);
    Rack.Members[0].Protected=true;
    CHECK(!Find(1).FreeMm);
    Rack.Members[0].Protected=false;
    ++Rack.Members[0].Ref.History;
    CHECK(!Find(1).FreeMm);
    --Rack.Members[0].Ref.History;
    auto Moved=Q::MovePack(G,{91,G.Revision,103,15,true,true,true});
    CHECK(Moved.Status==Q::PackResult::Ready);
    CHECK(!FindRackOffcut(R,Rack,Moved.Graph,Stock,Claims,Claims.Revision,1).FreeMm);
    const Q::ClaimOrder Order{91,Claims.Last.Sequence+1,Claims.Revision,500,781,Q::ClaimStep::Reserve,
        All.Choice.Piece,All.Choice.Hold};
    CHECK(Q::UpdateClaims(Claims,Order,{&Stock,1},true)==Q::ClaimResult::Applied);
    CHECK(!Find(1).FreeMm && Find(1).Choice.Status==Q::Selection::Unavailable);
    CHECK(Q::UpdateClaims(Claims,Order,{&Stock,1},true)==Q::ClaimResult::Replay);
}

#ifdef ARTISAN_TEST_NEIGHBORS
static void Transfer(const BeamReceipt& R,const Q::PackGraph& G)
{
    // These are views onto the same accepted member, not additional grants.
    const auto& I=R.Intent;
    const Q::BeamBay B{I.World,I.Rules,I.Site,I.SiteRevision,I.Assembly,I.Bay,I.Neighbor,14,15,90,7,8,R.Product.Material,R.Pattern.DefinitionRevision};
    Q::MemberStack Rack{91,89,1,70,2}, Stock{91,90,7,70,2};
    Rack.Members[0]={{R.Product.Item,R.Product.History}};
    Rack.Members[1]={{R.Spare.Item,R.Spare.History}};
    Stock.Members[0]={{101,1010}}; Stock.Members[1]={{102,1020}};
    const Q::BeamOffer Offer{B,779,89,1,7,Rack.Members[0].Ref};
    const Q::InstalledSet Frame{91,501,4};
    Q::BeamDelivery H;
    CHECK(Q::StageBeamDelivery(B,Rack,Stock,Frame,R.Product,Offer,{7,8,true,true,true,true,true},1003,3,H)==Q::Result::Applied);
    CHECK(H.Rack.Count==1 && H.Rack.Members[0]==Rack.Members[1] && H.Stock.Count==3);
    namespace K=Keystone;
    const auto& W=R.Survey.Wood;
    CHECK(W==Samples::Log && Samples::Origin()==R.Survey.Origin);
    CHECK(R.Product==Samples::Sawn(Samples::Prepared,1001) && R.Spare==Samples::Sawn(Samples::Offcut,1002));
    CHECK(K::CheckFit(Samples::Offcut,1,K::MillJoint)==K::Fit::Outside);
    const auto& Mass=R.Yield.Product;
    const K::Specimen Beam{I.World,0,R.Survey.Origin.NaturalSource,R.Product.Item,1,K::MillStock,K::Oak,
        K::Grade::MillSurveyed,{I.Mark.Length*1000,W.WidthMm*1000,W.DepthMm*1000,0,0},
        {std::uint64_t(Mass.Dry*1000),std::uint64_t(Mass.Water*1000),R.Product.Facts.MoisturePpm}};
    const auto Source=K::ReadTimber(W,R.Survey.Origin,K::MillLog,K::Oak,K::Grade::MillSurveyed);
    CHECK(Source && K::CheckInventory(Beam,R.Product)==K::Check::Ready);
    const auto& Y=R.Yield;
    CHECK(K::CheckProduct(*Source,R.Survey.Origin,Beam,R.Product,I.Recipe,
        {std::uint64_t(Y.Spare.Dry+Y.Waste.Dry)*1000,std::uint64_t(Y.Spare.Water+Y.Waste.Water)*1000})==K::Check::Ready);
    CHECK(K::CheckProduct(*Source,R.Survey.Origin,Beam,R.Product,I.Recipe,{0,0})==K::Check::Unbalanced);
    CHECK(K::CheckFit(Beam,1,K::MillJoint)==K::Fit::Within);
    for (auto U : {K::Unit::Inches,K::Unit::Metres})
        CHECK(K::Display(Beam.Dimensions.Length,U)->Original==3240000);
    const auto Move=Q::StageBeamLoad(G,H,R.Product,G.Revision,14,15,{7,8,true,true,true,true,true});
    CHECK(Move.Status==Q::PackResult::Ready);
    auto Claims=R.Cut.Claims;
    Q::BeamHold Hold;
    const Q::BeamFit Fit{B,780,8,8,4,Claims.Revision,{H.Delivered.Item,H.Delivered.History}};
    const Q::StockPiece Piece{R.Product.Item,I.Mark.Length,{},false,true};
    CHECK(Q::ReserveBeam(Claims,Hold,B,Fit,H.Stock,Frame,H.Delivered,Piece,8,10,30,true)==Q::Result::Applied);
    Q::BeamInstallation Installed;
    CHECK(Q::StageBeamInstall(B,Hold,Fit,Claims,Piece,H.Rack,H.Stock,Frame,H.Delivered,
        {91,501,4,8,11,1004,4,15,8},{true,true,true,true},11,Installed)==Q::Result::Applied);
    const auto Fitted=Q::StageFittedLoad(Move.Graph,Installed,Move.Graph.Revision,15,true);
    CHECK(Fitted.Status==Q::PackResult::Ready && FindPack(Fitted.Graph,R.Product.Item)==Q::MaxPackNodes);
    CHECK(Fitted.Graph.Nodes[FindPack(Fitted.Graph,103)]==G.Nodes[FindPack(G,103)]);
    CheckRack(R,Fitted.Graph,H.Rack,Installed.Claims);
    CHECK(Installed.Receipt.Stack.Count==2 && Installed.Receipt.Assembly.Count==1);
    Continuum::Repair Mill{};
    Mill.Site={91,4,500,6,501,11,12,14,15,90,7,8,70,3,{40},{41},{42},0,1};
    Mill.Source=R.Survey.Origin; Mill.Shaped=R.Product; Mill.Offcut=R.Spare;
    Mill.LossGrams=R.Yield.Waste.Total(); Mill.Stock=H.Stock;
    // The shaped-chain schema carries the offcut as a separate event.
    // QM retains its one rack location. Never duplicate it in Mill.Stock.
    Mill.Installed=Frame; Mill.Delivered=H.Delivered;
    CHECK(Continuum::Consistent(Mill));
    const Architect::Survey View{I.World,I.Rules,I.Site,I.SiteRevision,I.Assembly,I.Bay,I.Neighbor,
        14,15,90,7,8,R.Product.Material,R.Pattern.DefinitionRevision,H.Stock.Revision,Frame.Revision,1,Beam.Revision,
        Fit.Member,{I.Mark.Length,W.WidthMm,W.DepthMm},{{1500,1620,0,100,2600},{1500,1620,0,100,2600},80,60,100,100},
        {{0,0,500},0},0,1,{40},{41},{42}};
    const auto Clear=[](HomeSpan::Pose) { return HomeSpan::Block::Clear; };
    CHECK(Echoes::Willowbend.Matches(View) && Echoes::Willowbend.Matches(Mill.Site));
    const Architect::Intent Proposal{View,{View.Stock}};
    const auto Seats=Architect::Inspect(Proposal,View,9,Clear);
    CHECK(Seats.Fit.Ready() && Seats.Fit.Left.Along==120 && Seats.Fit.Right.Along==120);
    const std::array Homes{Continuum::Piece{{40},{73},{},{0,0,500},6},
        Continuum::Piece{{41},{73},{40},{171,171,500},15},Continuum::Piece{{42},{73},{40},{171,-171,500},15,18,3}};
    const Continuum::Intent Install{780,4,8,100,1003,8,{43},{74}};
    CHECK(Architect::Review(Proposal,View,Mill,Install,Homes,true,Clear)==HomeSpan::Block::Clear);
    CHECK(Architect::Review(Proposal,View,Mill,Install,Homes,false,Clear)==HomeSpan::Block::Rights);
    Mill.Stock=Installed.Receipt.Stack; Mill.Installed=Installed.Receipt.Assembly;
    Mill.Event=Installed.Receipt.Event; Mill.Accepted=Install;
    CHECK(Continuum::Consistent(Mill) && Mill.Receipt()==Installed.Receipt);
    CHECK(Continuum::Rejoin(Mill,Mill.Site,Mill.Accepted,true).Status==Continuum::Result::Replay);
    ++Mill.LossGrams;
    CHECK(!Continuum::Consistent(Mill));
    std::puts("PASS neighboring branches: prepared 100:1001 -> 100:1003 -> 100:1004, operations 779/780, rack retains 103 only");
}
#endif

template<class Publisher>
static void Exercise(BankCheckpoint& Bank,Publisher Publish)
{
    const auto A=Survey();
    auto G=Landing(A,Bank);
    const auto Stock=std::array<Q::StockPiece,1>{{{95,3780,{},false,true}}};
    const std::array<std::uint64_t,5> Live{13,14,15,95,96};
    auto C=Q::NewClaims(91);
    CHECK(UpdateClaims(C,{91,1,0,500,42,Q::ClaimStep::Reserve,95,{0,3780}},Stock,true)==Q::ClaimResult::Applied);
    CHECK(UpdateClaims(C,{91,2,1,500,42,Q::ClaimStep::Stage},Stock,true)==Q::ClaimResult::Applied);
    const auto Default=SuggestBeam(A.Survey,A.Pattern);
    const auto I=MarkBeam(A,778,G.Revision,Default);
    auto Page=OpenBeamStudy(A,778,G.Revision);
    CHECK(Page.Selected && Page.Intent==I && !BeamBlocker(Page,A,G.Revision));
    CHECK(!Page.CanStep(-1) && Page.CanStep(1));
    Page.Turn(); Page.Step(1);
    CHECK(Page.Yield.Fit==TimberFit::Ready && Page.Intent.Mark.FromTail &&
        Page.Intent.Mark.Length==3241 && !Page.CanStep(1));
    Page.Reset();
    CHECK(Page.Intent==I && BeamBlocker(Page,A,G.Revision+1));
    auto Away=A; Away.Focus.Reachable=false;
    CHECK(!OpenBeamStudy(Away,778,3).Selected && BeamBlocker(Page,Away,3));
    Away=A; Away.HandsFree=false;
    CHECK(BeamBlocker(Page,Away,3));
    Away=A; Away.Pattern.Length=3250;
    CHECK(BeamBlocker(Page,Away,3));
    const auto Y=MeasureBeam(A.Survey,A.Pattern,Default);
    CHECK(Y.Fit==TimberFit::Ready && Y.Useful==3730 && Y.Beam==Q::Segment{50,3290} && Y.Offcut==Q::Segment{3294,3780});
    CHECK(Y.Product==TimberMass{9600,2400} && Y.Spare==TimberMass{1440,360} && Y.Waste==TimberMass{160,40});
    auto Sliver=A.Survey;
    Sliver.TailLoss=489;
    CHECK(MeasureBeam(Sliver,A.Pattern,Default).Fit==TimberFit::Length);
    CHECK(SuggestBeam(Sliver,A.Pattern)==CutMark{3241,false});
    CHECK(!(BeamFacts(100,{321,10},930000).Known&Q::KnownMoisture));
    auto Bad=A;
    Bad.Survey.Wood.Defects[0]={70,95,0,42};
    CHECK(SuggestBeam(Bad.Survey,A.Pattern).FromTail);
    const auto Tail=OpenBeamStudy(Bad,778,3);
    CHECK(Tail.Intent.Mark.FromTail && Tail.ClearOffcutMm==441);
    const auto Alternate=PrepareBeam(Bad,Tail.Intent,C,G,Stock,Live);
    CHECK(Alternate.Status==CutStatus::Ready);
    BeamReceipt Decoded;
    CHECK(DecodeBeam(EncodeBeam(Alternate.Receipt),91,Decoded));
    Q::MemberStack Rack{91,89,1,70,1};
    Rack.Members[0]={{103,1002}};
    const auto& Claimed=Decoded.Cut.Claims;
    const auto Inspect=[&](Q::StockPiece Piece,std::int64_t Need) {
        return FindRackOffcut(Decoded,Rack,Alternate.Graph,Piece,Claimed,Claimed.Revision,Need);
    };
    const Q::StockPiece Remnant{103,486,{},false,true};
    const auto Sound=Inspect(Remnant,441);
    CHECK(Sound.FreeMm==461 && Sound.LongestMm==441 && Sound.Choice.Hold==Q::Segment{45,486});
    CHECK(Inspect(Remnant,442).Choice.Status==Q::Selection::Unavailable);
    const std::array<Q::Segment,2> Exclusions{{{0,30},{220,270}}};
    const auto Partial=Inspect({103,486,Exclusions,false,true},175);
    CHECK(Partial.FreeMm==391 && Partial.LongestMm==216 && Partial.Choice.Hold==Q::Segment{45,220});
    CHECK(!Inspect({103,486,{},false,false},1).FreeMm);
    CHECK(!Inspect({103,486,{},true,true},1).FreeMm);
    Bad.Survey.Wood.Defects[0]={3400,3510,0,25};
    Bad.Survey.Wood.Defects[1]={3292,3430,28,42}; // spans the kerf and overlaps the first defect
    const auto Head=OpenBeamStudy(Bad,778,3);
    CHECK(!Head.Intent.Mark.FromTail && Head.ClearOffcutMm==270);
    Bad.Survey.Wood.Defects[1]={};
    Bad.Survey.Wood.Defects[0]={700,795,0,42};
    CHECK(MeasureBeam(Bad.Survey,A.Pattern,Default).Fit==TimberFit::Defect);
    CHECK(PrepareBeam(Bad,I,C,G,Stock,Live).Status!=CutStatus::Ready);
    Bad=A; Bad.Pattern.MaxMoisturePpm=120000;
    CHECK(MeasureBeam(A.Survey,Bad.Pattern,Default).Fit==TimberFit::Wet);
    Bad=A; Bad.Pattern.Width=81;
    CHECK(MeasureBeam(A.Survey,Bad.Pattern,Default).Fit==TimberFit::Section);
    Bad=A; Bad.HandsFree=false;
    CHECK(PrepareBeam(Bad,I,C,G,Stock,Live).Status==CutStatus::Denied);
    Bad=A; Bad.Focus.Access.OutputReady=false;
    CHECK(BeamBlocker(Page,Bad,3) && PrepareBeam(Bad,I,C,G,Stock,Live).Status==CutStatus::Denied);
    Bad=A; Bad.Survey.Wood.ExactWaterGrams=2799; Bad.Survey.Origin.Facts.MassGrams=13999;
    CHECK(!SurveyMatches(Bad.Survey));
    auto WrongProject=C;
    WrongProject.Last.Project=WrongProject.Entries[0].Project=501;
    Bad=A; Bad.Consume.Project=501;
    CHECK(Q::ValidClaims(WrongProject));
    CHECK(PrepareBeam(Bad,I,WrongProject,G,Stock,Live).Status==CutStatus::Conflict);
    auto Lost=C;
    CHECK(UpdateClaims(Lost,{91,3,2,500,42,Q::ClaimStep::Release},Stock,true)==Q::ClaimResult::Applied);
    CHECK(PrepareBeam(A,I,Lost,G,Stock,Live).Status!=CutStatus::Ready);
    for (auto Length : {-1,0,3239,3729,3731,INT32_MAX})
        CHECK(PrepareBeam(A,MarkBeam(A,778,3,{Length,false}),C,G,Stock,Live).Status!=CutStatus::Ready);
    auto Full=G;
    while (Full.Count<Q::MaxPackNodes)
    {
        Full.Nodes[Full.Count]={4000+Full.Count,14,{1,1,{1,1,1}}};
        ++Full.Count;
    }
    CHECK(ValidateGraph(Full)==Q::PackResult::Ready);
    CHECK(PrepareBeam(A,I,C,Full,Stock,Live).Status==CutStatus::Unavailable);
    auto NoSpare=A; NoSpare.Spare={}; NoSpare.Pattern.Length=3730;
    const auto Whole=PrepareBeam(NoSpare,MarkBeam(A,778,3,{3730,false}),C,G,Stock,Live);
    BeamReceipt Restored;
    CHECK(Whole.Status==CutStatus::Ready && DecodeBeam(EncodeBeam(Whole.Receipt),91,Restored) && Restored==Whole.Receipt);
    const auto Initial=G;
    const auto Held=C;
    BeamReceipt Saved,Read;
    unsigned Writes=0;
    bool Fail=true;
    const auto Commit=[&](const PreparedBeam& Plan) {
        if (Fail || Plan.Receipt.Intent.GraphRevision!=G.Revision || Writes) return false;
        if (!Publish(Plan)) return false;
        ++Writes;
        Saved=Plan.Receipt; G=Plan.Graph; C=Saved.Cut.Claims;
        return true;
    };
    CHECK(ConfirmBeam(A,I,C,G,Stock,Live,nullptr,Commit,Read)==BeamResult::PublicationFailed);
    CHECK(G==Initial && C==Held && !Writes && Read==BeamReceipt{});
    Fail=false;
    const auto Reply=ConfirmBeam(A,I,C,G,Stock,Live,nullptr,Commit,Read);
    if (Reply==BeamResult::PublicationFailed)
    {
        CHECK(G==Initial && C==Held && !Writes && Read==BeamReceipt{});
        std::exit(42); // A different writer won the fixture's create-if-absent race.
    }
    CHECK(Reply==BeamResult::Accepted);
    CHECK(G.Count==6 && G.Revision==4 && FindPack(G,95)==Q::MaxPackNodes && FindPack(G,100)<G.Count &&
        FindPack(G,103)<G.Count && G.Nodes[FindPack(G,96)]==Initial.Nodes[3]);
    CHECK(Saved==Read && Saved.Yield==Y && C.Entries[0].Status==Q::ClaimStatus::Consumed);
    CHECK(Saved.Product.Facts.MassGrams==12000 && Saved.Spare.Facts.MassGrams==1800);
    CHECK(ConfirmBeam(A,I,C,G,{},{},&Saved,Commit,Read)==BeamResult::Replay && Read==Saved && Writes==1);
    auto Other=I; ++Other.Mark.Length;
    CHECK(ConfirmBeam(A,Other,C,G,{},{},&Saved,Commit,Read)==BeamResult::Conflict);
    CHECK(ConfirmBeam(A,I,C,G,Stock,Live,nullptr,Commit,Read)==BeamResult::Refused);
    Bad=A; Bad.Focus.Access.Authorized=false;
    CHECK(ConfirmBeam(Bad,I,C,G,{},{},&Saved,Commit,Read)==BeamResult::Denied && Writes==1);
    const auto Bytes=EncodeBeam(Saved);
    CHECK(DecodeBeam(Bytes,91,Restored) && Restored==Saved);
    auto WrongSite=Saved;
    WrongSite.Intent.Site=501;
    CHECK(!ValidBeamReceipt(WrongSite));
    auto Mixed=Bytes; Mixed.back()^=1;
    CHECK(!DecodeBeam(Mixed,91,Restored) && !DecodeBeam(Bytes,92,Restored));
    for (std::size_t N=0;N<Bytes.size();++N)
        CHECK(!DecodeBeam(std::span(Bytes).first(N),91,Restored));
    CHECK(Restored==Saved);
#ifdef ARTISAN_TEST_NEIGHBORS
    Transfer(Restored,G);
#endif
    std::printf("PASS W01-03 fixture: operations 776/777/778, beam 3240 mm, spare 486 mm, trim 50 + kerf 4 mm, receipt %zu bytes\n",Bytes.size());
    Bank.Graph=G;
}

int main(int argc,char** argv)
{
    // Optional two-process test in an explicitly supplied private directory.
    const bool Read=argc==3 && std::string_view(argv[1])=="read";
    auto Tray=std::make_unique<FMaterialPracticeState>();
    if (!Read)
    {
        BankCheckpoint Bank;
        CHECK(Tray->ChooseMember(103,true));
        CHECK(!Tray->CraftAtFieldBench(false,false,{203,209}) && !Tray->Next);
        CHECK(Tray->CraftAtFieldBench(true,false,{209,203}));
        const auto Basket=Tray->Encode();
        CHECK(!Basket.empty());
        // Test-only publication barrier. The caller owns a new private folder
        // with unique stage names. The complete snapshot becomes visible once.
        Exercise(Bank,[&](const PreparedBeam& Plan) {
            if (argc==1) return true;
            const bool Trial=argc==5 && std::string_view(argv[1])=="trial";
            CHECK(Trial || (argc==3 && std::string_view(argv[1])=="write"));
            if (Trial) CHECK(!std::filesystem::exists(argv[2]));
            std::ofstream File(argv[2],std::ios::binary);
            const auto Beam=EncodeBeam(Plan.Receipt);
            File.write(reinterpret_cast<const char*>(Beam.data()),Beam.size());
            const auto Graph=Q::EncodePackGraph(Plan.Graph);
            const auto Stone=Q::EncodeItemHistory(Bank.Stone);
            File.write(reinterpret_cast<const char*>(Graph.data()),Graph.size());
            File.write(reinterpret_cast<const char*>(Stone.data()),Stone.size());
            File.write(reinterpret_cast<const char*>(Bank.Retired.data()),Bank.Retired.size());
            File.write(reinterpret_cast<const char*>(Basket.data()),Basket.size());
            File.close();
            CHECK(File.good());
            if (!Trial) return true;
            const std::string_view Fault=argv[4];
            if (Fault=="before") std::_Exit(71);
            CHECK(Fault=="after" || Fault=="none");
            std::error_code Error;
            std::filesystem::create_hard_link(argv[2],argv[3],Error);
            if (Error==std::errc::file_exists) return false;
            CHECK(!Error);
            if (Fault=="after") std::_Exit(72);
            return true;
        });
    }
    else
    {
        std::ifstream File(argv[2],std::ios::binary|std::ios::ate);
        CHECK(File && File.tellg()==std::streamoff(BeamBytes+Q::PackGraphRecordSize+16+2*Q::ItemHistoryBytes));
        File.seekg(0);
        BeamRecord Bytes;
        File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
        BeamReceipt Loaded;
        CHECK(DecodeBeam(Bytes,91,Loaded) && Loaded.Intent.Operation==778 && Loaded.Product.Item==100 &&
            Loaded.Spare.Item==103 && Loaded.Survey.Origin.NaturalSource==1020);
        Q::PackGraphRecord Graph;
        Q::ItemHistoryRecord Stone;
        BankCheckpoint Bank;
        File.read(reinterpret_cast<char*>(Graph.data()),Graph.size());
        File.read(reinterpret_cast<char*>(Stone.data()),Stone.size());
        File.read(reinterpret_cast<char*>(Bank.Retired.data()),Bank.Retired.size());
        CHECK(Q::DecodePackGraph(Graph,91,Bank.Graph) && Q::DecodeItemHistory(Stone,91,Bank.Stone));
        CHECK(Bank.Retired[0]==1 && Bank.Retired[1]==1);
        CHECK(Bank.Graph.Count==6 && Bank.Graph.Revision==Loaded.Intent.GraphRevision+1);
        for (const auto* Piece : {&Loaded.Product,&Loaded.Spare})
        {
            const auto N=Q::FindPack(Bank.Graph,Piece->Item);
            CHECK(N<Bank.Graph.Count && Bank.Graph.Nodes[N].Parent==Loaded.Intent.Support);
            const auto& Form=Bank.Graph.Nodes[N].Shell;
            CHECK(std::uint64_t(Form.MassGrams)==Piece->Facts.MassGrams &&
                std::uint64_t(Form.EnvelopeMm[0])==Piece->Facts.LengthMm);
        }
        CHECK(Loaded.Cut.Claims.Entries[0].Status==Q::ClaimStatus::Consumed);
        Q::MemberStack Rack{91,89,1,70,1};
        Rack.Members[0]={{103,1002}};
        CheckRack(Loaded,Bank.Graph,Rack,Loaded.Cut.Claims);
        std::puts("PASS cold rack: offcut 103 has 486 mm claimable once, stale and moved stock excluded");
        const LooseSource Wood{91,1020,1,13,95,69,Family::Timber,Bank.Retired[0]!=0};
        const LooseSource Rock{91,1021,1,13,96,64,Family::Stone,Bank.Retired[1]!=0};
        CHECK(MatchesRetirement(Wood,Loaded.Survey.Origin) && MatchesRetirement(Rock,Bank.Stone));
        CHECK(!MatchesRetirement(Wood,Bank.Stone));
        const GatherFocus F{7,14,true,true,true,true,true};
        CHECK(InspectSource(Wood,F,Bank.Graph)==GatherCue::Taken && InspectSource(Rock,F,Bank.Graph)==GatherCue::Taken);
        CHECK(FindPack(Bank.Graph,95)==Q::MaxPackNodes && FindPack(Bank.Graph,96)<Bank.Graph.Count &&
            Bank.Graph.Nodes[FindPack(Bank.Graph,96)].Parent==14);
        auto A=Survey();
        A.FreshIds=false;
        BeamReceipt Reply;
        unsigned Rewrites=0;
        CHECK(ConfirmBeam(A,Loaded.Intent,Loaded.Cut.Claims,Bank.Graph,{},{},&Loaded,
            [&](const PreparedBeam&) { ++Rewrites; return false; },Reply)==BeamResult::Replay && Reply==Loaded && !Rewrites);
        const std::vector<std::uint8_t> Basket{std::istreambuf_iterator<char>(File),{}};
        CHECK(FMaterialPracticeState::Decode(Basket,*Tray));
    }
    CHECK(Tray->Twigs.Count==99 && Tray->Fiber.Count==8 && Tray->Latest.Item==800 && Tray->Next==1);
    CHECK(Tray->Latest.Parents[0]==Q::ItemRef{103,1003} && Tray->Latest.Parents[1].Item==203 &&
        Tray->Latest.Parents[2].Item==209 && !Tray->MemberById(103));
    const auto Visual=PresentBasket(Tray->Latest,{Tray->Archive.data(),Tray->Count});
    CHECK(Visual.Valid && Visual.Source==4003 && Visual.Twig==103);
    std::puts(Read ? "PASS cold beam + separate Field basket 800 / 103 + 203 + 209 / leftovers 99 + 8" :
        "PASS Field basket, explicit selection, exact histories");
}

#include "Samples.h"
#include "Homestead/HomePhysics.h"
#include "Quartermaster/StockLength.h"
#include <algorithm>
#include <vector>

using namespace Samples;
namespace Q=Quartermaster;

static void Stock()
{
    const auto log=ReadTimber(Log,Origin(),MillLog,Oak,Grade::MillSurveyed);
    KS_REQUIRE(log && log->Weight.TotalMg()==14000000 && log->Dimensions.Length==3780000);
    KS_REQUIRE(!ReadTimber(Log,Origin(),MillStock,Oak,Grade::MillSurveyed));
    KS_REQUIRE(!ReadTimber(Log,Origin(),MillLog,{"material.wood.birch",1},Grade::MillSurveyed));
    auto wrong=Log; ++wrong.ExactWaterGrams;
    KS_REQUIRE(!ReadTimber(wrong,Origin(),MillLog,Oak,Grade::MillSurveyed));
    const auto product=Sawn(Prepared,1001), spare=Sawn(Offcut,1002);
    KS_REQUIRE(CheckProduct(*log,Origin(),Prepared,product,620,
        {Offcut.Weight.DryMg+Loss.DryMg,Offcut.Weight.WaterMg+Loss.WaterMg})==Check::Ready);
    KS_REQUIRE(CheckProduct(*log,Origin(),Offcut,spare,620,
        {Prepared.Weight.DryMg+Loss.DryMg,Prepared.Weight.WaterMg+Loss.WaterMg})==Check::Ready);
    KS_REQUIRE(CheckProduct(*log,Origin(),Prepared,product,620,{1600000,399999})==Check::Unbalanced);
    KS_REQUIRE(CheckFit(Offcut,1,MillJoint)==Fit::Outside);
    Q::ItemHistory rock{91,1050,96,64,1,14,1021,7,Q::HistoryKind::Gathered};
    rock.Facts={Q::KnownMass,850};
    KS_REQUIRE(CheckInventory(LooseStone,rock)==Check::Ready && LooseStone.Weight.Kilograms()==.85);
    KS_REQUIRE(CheckFit(LooseStone,1,MillJoint)==Fit::WrongSpecies);
    std::puts("PASS lot 95: 14000 g = beam 100 12000 g + spare 103 1800 g + loss 200 g; stone 96 850 g excluded");
}

static void Repair()
{
    // Echoes site 500 r6. No change to the adjacent opening 12.
    const auto shaped=Sawn(Prepared,1001);
    Q::ItemHistory handoff{91,1003,100,70,3,14,0,7,Q::HistoryKind::Transferred,1};
    handoff.Context=779;
    handoff.Parents[0]={shaped.Item,shaped.History};
    Q::MemberStack stack{91,90,8,70,3};
    stack.Members[0]={{100,1003}};
    stack.Members[1]={{101,1010}};
    stack.Members[2]={{102,1020}};
    const Q::InstalledSet frame{91,501,4};
    const auto selection=Q::PickMembers(stack,{&Prepared.Item,1},true);
    const Q::InstallationOrder order{91,501,4,8,11,1004,4,15,8};
    const auto inspect=[&](const Specimen& piece) {
        // Host access and bearing are fixtures. Homestead still owns clearance.
        const bool compatible=CheckInventory(piece,handoff)==Check::Ready &&
            CheckFit(piece,1,MillJoint)==Fit::Within && HomePhysics::BeamBearing(9,0);
        return Q::InstallMember(stack,frame,selection,handoff,order,{true,true,compatible,true});
    };
    auto miss=Prepared;
    miss.Dimensions.Width=80551; // 80.551 +/- .050 mm, minimum exceeds 80.500
    KS_REQUIRE(CheckFit(miss,1,MillJoint)==Fit::Outside);
    const auto denied=inspect(miss);
    KS_REQUIRE(denied.Status==Q::PackResult::Denied && denied.Stack==stack && denied.Assembly==frame);
    auto edge=miss; --edge.Dimensions.Width;
    KS_REQUIRE(CheckFit(edge,1,MillJoint)==Fit::Measure);
    edge.Dimensions.Width=80450;
    KS_REQUIRE(CheckFit(edge,1,MillJoint)==Fit::Within);
    KS_REQUIRE(Display(miss.Dimensions.Width,Unit::Inches)->Text==Display(edge.Dimensions.Width,Unit::Inches)->Text);
    edge.Class=Grade::Model;
    KS_REQUIRE(CheckFit(edge,1,MillJoint)==Fit::WrongGrade);
    edge=Prepared; edge.Binding.Revision=0;
    KS_REQUIRE(CheckFit(edge,1,MillJoint)==Fit::WrongForm);
    KS_REQUIRE(CheckFit(Prepared,2,MillJoint)==Fit::Stale);
    edge=Prepared; edge.Weight={9000000,2700000,300000};
    KS_REQUIRE(CheckFit(edge,1,MillJoint)==Fit::Wet);
    KS_REQUIRE(!HomePhysics::BeamBearing(1,0));
    const auto plan=inspect(Prepared);
    const auto receipt=Q::MakeInstallationReceipt(plan,order,780,true);
    KS_REQUIRE(Q::ValidInstallationReceipt(receipt) && receipt.Event.Item==100 && receipt.Event.History==1004);
    KS_REQUIRE(receipt.Stack.Count==2 && receipt.Assembly.Count==1 && receipt.Assembly.Members[0].Slot==11);
    const auto frozen=Q::EncodeInstallationReceipt(receipt);
    const std::array specimens{Prepared,miss,Finished};
    const auto before=specimens;
    for (int cycle=0; cycle<100; ++cycle)
    {
        for (auto u : {Unit::Millimetres,Unit::Metres,Unit::Inches})
        {
            for (const auto& piece : specimens)
            {
                const auto d=piece.Dimensions;
                for (auto length : {d.Length,d.Width,d.Depth})
                {
                    const auto view=Display(length,u);
                    KS_REQUIRE(view && view->Original==length && !view->Text.empty());
                }
            }
            KS_REQUIRE(CheckFit(specimens[0],1,MillJoint)==Fit::Within);
            KS_REQUIRE(CheckFit(specimens[1],1,MillJoint)==Fit::Outside);
            KS_REQUIRE(CheckFit(specimens[2],1,ModelJoint)==Fit::Within);
            KS_REQUIRE(before==specimens && Q::EncodeInstallationReceipt(receipt)==frozen);
        }
    }
    Q::InstallationReceipt restored;
    KS_REQUIRE(Q::DecodeInstallationReceipt(frozen,91,restored) && restored==receipt);
    KS_REQUIRE(Q::ReadInstallationReceipt(restored,plan.Stack,plan.Assembly,true,true)==Q::InstallationReadback::Exact);
    const auto retry=Q::InstallMember(plan.Stack,plan.Assembly,selection,handoff,order,{true,true,true,true});
    KS_REQUIRE(retry.Status==Q::PackResult::Stale && retry.Stack==plan.Stack && retry.Assembly==plan.Assembly);
    const std::array history{Origin(),shaped,handoff};
    const auto trace=Q::TraceHistory(restored.Event,history,true);
    KS_REQUIRE(trace.Status==Q::HistoryStatus::Complete && trace.Events.size()==4 && trace.Events.front()==Origin());
    auto corrupt=frozen;
    corrupt[0]^=1;
    KS_REQUIRE(!Q::DecodeInstallationReceipt(corrupt,91,restored) && restored==receipt);
    std::puts("PASS 3240x80x80 mm, 80.450 within / 80.550 measure / 80.551 outside; receipt 780 intact, stale retry rejected");
    std::puts("PASS 100 cycles x 3 units x 9 lengths: unchanged specimens, fits, IDs and receipt bytes");
}

static void Regroup()
{
    Q::MemberStack source{70,80,1,20,100}, rack{70,81,1,20,0};
    std::vector<Q::ItemHistory> histories;
    for (Key i=0; i<100; ++i)
    {
        auto survey=Rain;
        survey.Source+=2*i;
        survey.Item+=2*i;
        const auto piece=ReadTwig(survey,Exposure(survey,i%2 ? 100000 : 470000));
        KS_REQUIRE(piece);
        histories.push_back(Gathered(*piece,2000+i,i+1));
        source.Members[i]={{piece->Item,histories.back().History}};
    }
    const auto initial=source;
    for (int move=0; move<10; ++move)
    {
        std::array<Key,10> ids{};
        for (std::size_t i=0; i<ids.size(); ++i) ids[i]=source.Members[i].Ref.Item;
        const auto pick=Q::PickMembers(source,ids,true);
        const auto plan=Q::MoveMembers(source,rack,pick,rack.Revision,true,true,true);
        KS_REQUIRE(plan.Status==Q::PackResult::Ready);
        source=plan.Source;
        rack=plan.Destination;
    }
    KS_REQUIRE(!source.Count && rack.Count==100 && rack.Members==initial.Members);
    for (std::size_t i=0; i<100; ++i)
        KS_REQUIRE(rack.Members[i].Ref==Q::ItemRef{histories[i].Item,histories[i].History});
    std::puts("PASS 100 distinct references through ten Quartermaster splits and recombinations");
}

int main()
{
    Stock();
    Repair();
    Regroup();
}

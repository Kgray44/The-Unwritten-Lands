#include "LeadRoute.h"
#include "WinchGuide.h"
#include <string_view>
#include "../../Source/UnwrittenLands/Engineering/WireContact.h"
#include <cassert>
#include <memory>

using namespace WayfinderII::Jig;
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

struct Stand
{
    Composer Drive;
    Editor Edit;
    Knife Blade;
    Grant AccessNow{7,31,Access::Edit};
    Id Hidden=0;
    bool ClearPath=true;
    int Submits=0;
    bool Visible(Id Which) const {return Which!=Hidden;}
    bool Clear(Vec) const {return ClearPath;}
    Snapshot Read() const {return Observe(AccessNow,Drive,Blade);}
    Proposal Preview(Stamp Seen,const Request& Q) {return Edit.Preview(AccessNow,Drive,Blade,Seen,Q);}
    Reply Cancel(Token T) {return Edit.Cancel(T);}
    Reply Submit(Token T) {++Submits; return Edit.Commit(AccessNow,Drive,Blade,T);}
    Id Install(Kind Type,double Y)
    {
        Placement P{Make(Type)};
        P.Raw.Pos.Y=Y;
        const auto A=Preview(Read().Seen,P);
        assert(A.State.Status==Result::Preview);
        assert(Submit(A.Key).Status==Result::Committed);
        return A.Item;
    }
};

int main()
{
    Layout Starter;
    auto FitHintPart=[&](Kind Type,double Y){
        auto Item=Make(Type);
        Item.Pos.Y=Y;
        assert(Starter.Put(Item));
        return Starter.Next-1;
    };
    const auto Gen=FitHintPart(Kind::Generator,-70.);
    const auto KnifeId=FitHintPart(Kind::Switch,20.);
    assert(!StarterHint(Starter));
    const auto BeforeLoad=Starter;
    const auto Rotor=FitHintPart(Kind::Motor,120.);
    assert(StarterHint(Starter)->Pair.Uses(Gen,0));
    assert(Starter.Connect({0,Gen,KnifeId,0,0}));
    auto Tip=StarterHint(Starter);
    assert(Tip && Tip->Pair.Uses(Rotor,0) && std::string_view(Tip->Text)=="Try switch - to motor +");
    const auto BeforePolarity=Starter;
    assert(Starter.Connect({0,KnifeId,Rotor,1,1}));
    assert(!StarterHint(Starter)); // allow reversed wiring without suggesting a short
    Starter=BeforePolarity;
    assert(Starter.Connect({0,KnifeId,Rotor,1,0}));
    Tip=StarterHint(Starter);
    assert(Tip && Tip->Pair.Uses(Rotor,1) && std::string_view(Tip->Text)=="Try motor - to generator -");
    assert(Starter.Connect({0,Rotor,Gen,1,1}) && !StarterHint(Starter));
    Starter=BeforePolarity;
    FitHintPart(Kind::Lamp,175.);
    assert(!StarterHint(Starter));
    Starter=BeforeLoad;
    const auto Pack=FitHintPart(Kind::Battery,75.);
    assert(StarterHint(Starter)->Pair.Uses(Gen,0));
    const auto Load=FitHintPart(Kind::Switch,125.);
    // Topology-only fixture. Use already-routed records so the comparison
    // is independent of geometric lead clearance, tested below by Stand.
    // Either physical switch may become the charge switch. A custom
    // connection or reversed motor must suppress the default suggestion.
    const auto BeforeDevice=Starter;
    const auto MotorId=FitHintPart(Kind::Motor,181.);
    const auto MotorLayout=Starter;
    for (bool Swap:{false,true})
    {
        Starter=MotorLayout;
        const auto Charge=Swap ? KnifeId : Load,Run=Swap ? Load : KnifeId;
        assert(!BatteryHint(Starter));
        const Wire Order[]={{0,Gen,Charge,0,0},{0,Charge,Pack,1,0},{0,Pack,Gen,1,1},
            {0,Pack,Run,0,0},{0,Run,MotorId,1,0},{0,MotorId,Pack,1,1}};
        for (int I=0;I<6;++I)
        {
            const auto& Lead=Order[I];
            if (I>0)
            {
                const auto NextHint=StarterHint(Starter);
                assert(NextHint && NextHint->Pair==Lead);
            }
            if (I==4)
            {
                auto Reverse=Starter;
                Reverse.Cables[Reverse.Wires++]={99,Run,MotorId,1,1};
                assert(!StarterHint(Reverse));
            }
            Starter.Cables[Starter.Wires++]={std::uint32_t(100+I),Lead.B,Lead.A,Lead.To,Lead.From};
        }
        assert(!BatteryHint(Starter));
    }
    Starter=MotorLayout;
    auto StopPart=Make(Kind::Limit);
    const auto StopId=StopPart.Id=Starter.Next++;
    Starter.Parts[Starter.Count++]=StopPart;
    const Wire ThroughLimit[]={{0,Gen,KnifeId,0,0},{0,KnifeId,Pack,1,0},{0,Pack,Gen,1,1},
        {0,Pack,Load,0,0},{0,Load,StopId,1,0},{0,StopId,MotorId,1,0},{0,MotorId,Pack,1,1}};
    for (int I=0;I<7;++I)
    {
        const auto Suggest=StarterHint(Starter);
        if (I==0) assert(!Suggest);
        else assert(Suggest && Suggest->Pair==ThroughLimit[I]);
        Starter.Cables[Starter.Wires]=ThroughLimit[I];
        Starter.Cables[Starter.Wires++].Id=std::uint32_t(110+I);
    }
    assert(!StarterHint(Starter));
    {
        auto Test=std::make_unique<Snapshot>();
        auto& View=*Test;
        View.Read.Status=View.Write.Status=Result::Available;
        auto& Board=View.Installed;
        Board=Starter;
        auto& Energy=View.BySlot[Board.Index(Pack)];
        Energy.Owner=Pack;
        Energy.StoredJ=0.;
        assert(std::string_view(WinchGuide(View).Title)=="Battery empty");
        Energy.StoredJ=80.;
        assert(WinchGuide(View).Stock==Kind::Gear);
        auto PutTest=[&](Kind Type,double Y,double Z){
            auto P=Make(Type);
            P.Pos.Y=Y; P.Pos.Z=Z; P.Id=Board.Next++;
            Board.Parts[Board.Count++]=P;
            return P.Id;
        };
        PutTest(Kind::Gear,195.,142.);
        assert(WinchGuide(View).Stock==Kind::Bearing);
        PutTest(Kind::Gear,135.,142.);
        assert(WinchGuide(View).Stock==Kind::Drum);
        PutTest(Kind::Drum,135.,142.);
        assert(WinchGuide(View).Stock==Kind::Load);
        const auto Sled=PutTest(Kind::Load,130.,35.);
        auto& Stop=Board.Parts[Board.Index(StopId)];
        Stop.Pos={33.,130.,85.};
        auto& Live=View.BySlot[Board.Index(Sled)];
        assert(!HoistReading(View,Sled));
        Live.Owner=Sled;
        assert(HoistReading(View,Sled)==&Live && !HoistReading(View,Pack));
        Live.HeightM=.4; Live.LineMps=0.;
        auto& Run=Board.Parts[Board.Index(Load)];
        Run.Closed=true;
        Stop.Pressed=true;
        auto Title=[&](){return std::string_view(WinchGuide(View).Title);};
        assert(Title().find("Limit pressed")==0);
        Run.Closed=false;
        assert(Title().find("To lower")==0);
        for (int I=0;I<3;++I) Board.Unplug(4);
        assert(Title()=="Reverse at rest");
        Board.Cables[Board.Wires++]={201,Load,MotorId,1,1};
        Board.Cables[Board.Wires++]={202,MotorId,Pack,0,1};
        assert(Title()=="Reverse connected");
        Run.Closed=true;
        Live.HoistStatus="Lowering"; Live.LineMps=-.25;
        assert(Title()=="Lowering" && WinchGuide(View).SwitchToOpen==Run.Id);
        Live.HeightM.reset();
        assert(Title()=="Height unavailable" && WinchGuide(View).SwitchToOpen==Run.Id);
        Live.HeightM=NAN;
        assert(Title()=="Height unavailable");
        Live.HeightM=0.; Live.LineMps=0.;
        assert(Title()=="On bed" && WinchGuide(View).SwitchToOpen==Run.Id);
        Run.Closed=false;
        assert(!WinchGuide(View).SwitchToOpen);
        assert(Title()=="Restore the stop");
        Board.Wires=3;
        Stop.Pressed=false;
        Run.Pos={33.,112.,215.};
        assert(WinchGuide(View).Stock==Kind::Limit);
        const auto Foot=PutTest(Kind::Limit,152.,35.);
        auto& Bed=Board.Parts[Board.Index(Foot)];
        Bed.Pos.X=33.; Bed.Spin=Tau*.5; Bed.Pressed=true;
        assert(WinchGuide(View).Stock==Kind::Switch);
        const auto Down=PutTest(Kind::Switch,165.,245.);
        const auto Back=PutTest(Kind::Switch,145.,215.);
        const auto Home=PutTest(Kind::Switch,205.,215.);
        const Wire Bridge[]={{0,Pack,Load,0,0},{0,Load,StopId,1,0},{0,StopId,MotorId,1,0},
            {0,MotorId,Back,1,1},{0,Back,Pack,0,1},{0,Pack,Down,0,0},{0,Down,Foot,1,0},
            {0,Foot,MotorId,1,1},{0,MotorId,Home,0,1},{0,Home,Pack,0,1}};
        for (const auto& Link:Bridge)
        {
            const auto Advice=GuideLead(View,true);
            assert(Advice && Advice->Pair==Link && !GuideLead(View,false));
            Board.Cables[Board.Wires]={std::uint32_t(400+Board.Wires),Link.B,Link.A,Link.To,Link.From,140.};
            ++Board.Wires;
        }
        auto& UpReturn=Board.Parts[Board.Index(Back)];
        auto& DownFeed=Board.Parts[Board.Index(Down)];
        auto& DownReturn=Board.Parts[Board.Index(Home)];
        std::swap(UpReturn.Pos,DownFeed.Pos);
        ReturnPath Roles;
        TwoStops(View,Roles);
        assert(Roles.Complete && Roles.Switch[0]==Load && Roles.Switch[1]==Back &&
            Roles.Switch[2]==Down && Roles.Switch[3]==Home);
        assert(Title()=="Bed limit open" && !GuideLead(View,true));
        UpReturn.Closed=true;
        assert(Title()=="Up return closed");
        Run.Closed=true;
        DownFeed.Closed=true;
        assert(Title()=="Isolate the motor");
        DownFeed.Closed=false;
        Bed.Pressed=false; Stop.Pressed=true; Live.HeightM=.38;
        assert(WinchGuide(View).SwitchToOpen==Load);
        Run.Closed=false;
        assert(WinchGuide(View).SwitchToOpen==Back);
        assert(std::string_view(WinchGuide(View).Detail)=="Open up return");
        UpReturn.Closed=false;
        assert(Title()=="Upper limit open");
        DownReturn.Closed=true;
        assert(Title()=="Down return closed");
        DownFeed.Closed=true;
        Stop.Pressed=false; Bed.Pressed=true; Live.HeightM=0.;
        assert(WinchGuide(View).SwitchToOpen==Down);
        DownFeed.Closed=DownReturn.Closed=false;
        assert(Title()=="Bed limit open");
        Board.Cables[12].From=0;
        assert(Title()=="Custom wiring" && !GuideLead(View,true));
        View.Read.Status=Result::Unavailable;
        assert(!HoistReading(View,Sled));
        assert(std::string_view(WinchGuide(View).Detail)=="Waiting for the bench");
    }
    Starter.Unplug(5);
    assert(StarterHint(Starter) && StarterHint(Starter)->Pair==ThroughLimit[5]);
    Starter.Cables[4].B=MotorId; // motor bypasses the stop. Never suggest a second path.
    assert(!StarterHint(Starter));
    Starter=BeforeDevice;
    const auto Bulb=FitHintPart(Kind::Lamp,181.);
    assert(!StarterHint(Starter));
    assert(Starter.Connect({0,KnifeId,Gen,0,0}));
    assert(StarterHint(Starter)->Pair.Uses(Pack,0));
    assert(Starter.Connect({0,KnifeId,Pack,1,0}));
    assert(Starter.Connect({0,Pack,Gen,1,1}));
    assert(StarterHint(Starter)->Pair.Uses(Load,0));
    assert(Starter.Connect({0,Pack,Load,0,0}));
    assert(StarterHint(Starter)->Pair.Uses(Bulb,0));
    assert(Starter.Connect({0,Load,Bulb,1,0}));
    assert(StarterHint(Starter)->Pair.Uses(Pack,1));
    assert(Starter.Connect({0,Bulb,Pack,1,1}) && !StarterHint(Starter));
    {
        auto Sample=std::make_unique<Snapshot>();
        auto& V=*Sample;
        V.Installed=Starter;
        V.Read.Status=V.Write.Status=Result::Available;
        auto& Meter=V.BySlot[Starter.Index(Pack)];
        Meter.Owner=Pack;
        assert(!EmptyPackHint(V,false));
        Meter.StoredJ=0.;
        for (bool A:{false,true}) for (bool D:{false,true})
        {
            V.Installed.Parts[Starter.Index(KnifeId)].Closed=A;
            V.Installed.Parts[Starter.Index(Load)].Closed=D;
            const auto* Prompt=EmptyPackHint(V,false);
            assert(Prompt);
            const std::string_view TipText(Prompt);
            assert((TipText.find("Close")!=std::string_view::npos)==!A);
            assert((TipText.find("lamp")!=std::string_view::npos)==D);
            assert(std::string_view(EmptyPackHint(V,true)).find("press C")==std::string_view::npos);
        }
        Meter.StoredJ=1.; assert(!EmptyPackHint(V,false));
        Meter.StoredJ=0.; Meter.Owner=0; assert(!EmptyPackHint(V,false));
        Meter.Owner=Pack; V.Turning=true; assert(!EmptyPackHint(V,false));
        V.Turning=false; V.Installed.Cables[5].To=0; assert(!EmptyPackHint(V,false));
    }
    Starter=BeforeLoad;
    const auto Light=FitHintPart(Kind::Lamp,120.);
    assert(StarterHint(Starter)->Pair.Uses(Gen,0));
    assert(Starter.Connect({0,KnifeId,Gen,0,0}));
    assert(StarterHint(Starter)->Pair.Uses(KnifeId,1));
    assert(Starter.Connect({0,KnifeId,Light,1,0}));
    assert(StarterHint(Starter)->Pair.Uses(Gen,1));
    assert(Starter.Connect({0,Light,Gen,1,1}) && !StarterHint(Starter));
    Starter.Unplug(0);
    FitHintPart(Kind::Lamp,175.);
    assert(!StarterHint(Starter));

    auto H=std::make_unique<Stand>();
    auto& Host=*H;
    const Id SwitchId=Host.Install(Kind::Switch,-60.), LampId=Host.Install(Kind::Lamp,20.);
    auto View=Host.Read();
    const auto Aim=Sight{View.Inspect(LampId).Shape.Post(1)-Vec{120,0,0},{1,0,0}};
    int Drawn=0;
    auto Paint=[&](Vec,Vec,Trace){++Drawn;};
    LeadRoute Route;
    assert(Route.Pick(View,Host,SwitchId,2).Status==Result::Rejected && !Route.Started());
    auto Join=[&]{
        assert(Route.Pick(View,Host,SwitchId,0).Status==Result::Available);
        assert(!Route.Show(View,Host,Aim,Paint) && Drawn>0);
        assert(Route.Pick(View,Host,SwitchId,0).Why==Reason::SamePost);
        assert(Route.Pick(View,Host,LampId,1).Status==Result::Preview);
        const auto* Draft=Route.Show(View,Host,Aim,Paint);
        assert(Draft && Draft->Lead && Draft->Key.Sequence && !Host.Read().Installed.Wires);
        return Draft->Key;
    };
    const auto First=Join();
    Route.Cancel(Host);
    assert(!Route.Started() && Route.Confirm(View,Host,First).Status==Result::Rejected);
    const auto Hidden=Join();
    Host.Hidden=LampId;
    assert(Route.Confirm(View,Host,Hidden).Status==Result::Rejected && !Route.Started());
    Host.Hidden=0;
    const auto Occluded=Join();
    Host.ClearPath=false;
    assert(Route.Confirm(View,Host,Occluded).Status==Result::Rejected && !Route.Started());
    Host.ClearPath=true;
    const auto Stale=Join();
    ++Host.AccessNow.Binding;
    View=Host.Read();
    assert(Route.Confirm(View,Host,Stale).Status==Result::Rejected && !Route.Started());
    const auto Fit=Join();
    assert(Route.Confirm(View,Host,First).Status==Result::Rejected);
    assert(Host.Submits==2 && Route.Paired());
    assert(Route.Confirm(View,Host,Fit).Status==Result::Committed);
    View=Host.Read();
    assert(View.Installed.Wires==1 && Host.Submits==3);
    assert(Route.Confirm(View,Host,Fit).Status==Result::Rejected && Host.Submits==3);
    assert(Route.Pick(View,Host,SwitchId,0).Status==Result::Available);
    assert(Route.Pick(View,Host,LampId,1).Why==Reason::Duplicate);
    assert(!Route.Paired());
    Route.Cancel(Host);

    // Wire repeatedly from one visible terminal. Check both endpoint
    // orders, stable post identity, and the existing whole-bench budget.
    for (int I=1;I<MaxWires;++I)
    {
        Placement Lamp{Make(Kind::Lamp)};
        Lamp.Raw.Pos.Y=55.+30.*(I%6);
        Lamp.Raw.Pos.Z=36.+35.*(I/6);
        const auto PartDraft=Host.Preview(Host.Read().Seen,Lamp);
        assert(PartDraft.State.Status==Result::Preview);
        assert(Host.Submit(PartDraft.Key).Status==Result::Committed);
        View=Host.Read();
        const auto A=I%2 ? SwitchId : PartDraft.Item;
        const auto B=I%2 ? PartDraft.Item : SwitchId;
        assert(Route.Pick(View,Host,A,0).Status==Result::Available);
        assert(Route.IsSource(A,0) && !Route.IsSource(B,0));
        assert(Route.Pick(View,Host,B,0).Status==Result::Preview);
        const auto Key=Route.Show(View,Host,Aim,Paint)->Key;
        assert(Route.Confirm(View,Host,Key).Status==Result::Committed);
    }
    View=Host.Read();
    assert(View.Installed.Wires==MaxWires);
    assert(!Route.Paired() && !LeadStart::Take(View,SwitchId,0));
    assert(View.Inspect(SwitchId).Sockets.Items[0].Attached==MaxWires);
    assert(CheckPosts(View.Installed,{0,SwitchId,LampId,1,0}).Why==Reason::Limit);
    const Jacket::Sleeves Ends(View.Installed);
    for (int I=0;I<MaxWires;++I)
    {
        assert(Ends.Valid[I]);
        const auto& Path=Ends.Paths[I];
        for (auto Held : {Id{},LampId,SwitchId})
        {
            auto Sample=[&](const Jacket::Sleeves* Prepared){
                return Jacket::Nearby(View.Installed,I,Jacket::At(Path.P[2]),Jacket::At(Path.P[3]),
                    Path.FreeCm,WireDetail::Radius,Held,Prepared);
            };
            assert(Sample(nullptr)==Sample(&Ends));
        }
    }
    assert(View.Installed.Remove(SwitchId) && View.Installed.Wires==0);
}

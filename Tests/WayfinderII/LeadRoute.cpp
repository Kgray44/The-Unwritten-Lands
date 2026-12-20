#include "LeadRoute.h"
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

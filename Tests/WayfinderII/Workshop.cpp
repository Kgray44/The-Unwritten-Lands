#include "WorkshopHands.h"
#include "RimRoute.h"
#include <cassert>
#include <memory>

int main()
{
    using namespace WayfinderII::Jig;
    using namespace Ingenuity::Forge;
    using namespace Ingenuity::Forge::Spatial;
    struct Station
    {
        Composer& Parts;
        Editor& Tool;
        Knife& Switch;
        Grant& AccessNow;
        Id Hidden=0;
        bool Visible(Id Item) const { return Item!=Hidden; }
        Proposal Preview(Stamp Seen,Loop L){return Tool.Preview(AccessNow,Parts,Switch,Seen,L);}
        void Cancel(Token Key){Tool.Cancel(Key);}
        Reply Submit(Token Key){return Tool.Commit(AccessNow,Parts,Switch,Key);}
    };
    auto Host=std::make_unique<Composer>();
    auto Tool=std::make_unique<Editor>();
    Knife Switch{};
    Grant AccessNow{8,44,Access::Edit};
    auto Read=[&]{ return Observe(AccessNow,*Host,Switch); };
    auto Draft=[&](Request Q){ return Tool->Preview(AccessNow,*Host,Switch,Read().Seen,Q); };
    auto Place=[&](Kind Type,double Y){
        Placement Stock{Make(Type)};
        Stock.Raw.Pos.Y=Y;
        auto Item=Draft(Stock);
        assert(Item.State.Status==Result::Preview);
        assert(Tool->Commit(AccessNow,*Host,Switch,Item.Key).Status==Result::Committed);
        return Item.Item;
    };
    Place(Kind::Gear,-60.);
    Place(Kind::Gear,20.);
    Placement Middle{Make(Kind::Gear)};
    Middle.Raw.Pos.Y=-19.;
    Middle.Magnet=true;
    const auto P=Draft(Middle);
    int Contacts=0,Leads=0,Belts=0,Chains=0,Total=0;
    auto Draw=[&](Vec A,Vec B,Trace T){
        assert(std::isfinite(A.Norm()+B.Norm()));
        ++Total;
        Contacts+=int(T==Trace::Connected);
        Leads+=int(T==Trace::Lead);
        Belts+=int(T==Trace::Belt);
        Chains+=int(T==Trace::Chain);
    };
    const auto S=Read();
    assert(Preview(S,S.Seen,P,Draw) && P.Neighbours.Count==2 && Contacts==18);
    const int Painted=Total;
    ++AccessNow.Binding;
    assert(!Preview(Read(),S.Seen,P,Draw) && Total==Painted);
    for (auto Type:{Kind::Pulley,Kind::Sprocket})
    {
        Host=std::make_unique<Composer>();
        const auto A=Place(Type,-60.),B=Place(Type,20.);
        auto Third=Make(Type);
        Third.Pos.Y=-20.;
        Third.Pos.Z+=90.;
        auto Top=Draft(Placement{Third});
        assert(Top.Key.Sequence && Tool->Commit(AccessNow,*Host,Switch,Top.Key).Status==Result::Committed);
        const auto Different=Place(Type==Kind::Pulley ? Kind::Sprocket : Kind::Pulley,120.);
        Station Bench{*Host,*Tool,Switch,AccessNow};
        RimRoute Route;
        auto View=Read();
        assert(Route.Pick(View,Bench,A).Status==Result::Available);
        assert(Route.Pick(View,Bench,A).Why==Reason::Duplicate);
        assert(Route.Pick(View,Bench,Different).Why==Reason::WrongKind);
        Bench.Hidden=B;
        assert(Route.Pick(View,Bench,B).Why==Reason::UnknownPart);
        Bench.Hidden=0;
        assert(Route.Pick(View,Bench,B).Status==Result::Preview);
        int Count=0;
        auto Mark=[&](const Part& R,int N){assert(N==++Count && R.Type==Type);};
        auto Path=Route.Show(View,Bench,Mark);
        assert(Count==2 && Path && Path->Path && Path->Path->Engaged && Preview(View,View.Seen,*Path,Draw));
        const Token Original=Path->Key;
        const auto Length=Path->Path->Rest;
        const auto Step=Path->Path->Links ? Path->Path->PitchCm : .2;
        Route.Adjust(View,Bench,1);
        assert(Path->Path && std::abs(Path->Path->Rest-Length-Step)<1.e-7);
        assert(Route.Confirm(View,Bench,Original).Status==Result::Rejected);
        for (int I=0;I<32 && Path->Key.Sequence;++I) Route.Adjust(View,Bench,1);
        assert(!Path->Key.Sequence && Path->State.Why==Reason::Slack);
        assert(Route.Adjust(View,Bench,0).Status==Result::Preview);
        assert(Route.Pick(View,Bench,Top.Item).Status==Result::Preview);
        Count=0;
        assert(Route.Show(View,Bench,Mark) && Count==3);
        assert(Route.Undo(View,Bench).Status==Result::Preview && Path->Path->Count==2);
        const auto Old=Path->Key;
        Bench.Hidden=A;
        assert(!Route.Show(View,Bench,Mark) && Bench.Submit(Old).Status==Result::Rejected);
        Bench.Hidden=0;
        Route.Pick(View,Bench,A);
        Route.Pick(View,Bench,B);
        const auto Lost=Path->Key;
        ++AccessNow.Binding;
        assert(Route.Confirm(Read(),Bench,Lost).Status==Result::Rejected && !Read().Installed.Routes);
        View=Read();
        Route.Pick(View,Bench,A);
        Route.Pick(View,Bench,B);
        const auto Live=Path->Key;
        assert(Route.Confirm(View,Bench,Live).Status==Result::Committed && Read().Installed.Routes==1);
        assert(Route.Confirm(Read(),Bench,Live).Status==Result::Rejected);
        auto Running=Read();
        assert(!Pull(Running,Different) && !Pull(Running,Top.Item));
        assert(Pull(Running,A)==Running.TractionN[0] && Pull(Running,B)==Running.TractionN[0]);
        Running.TractionN[0]=17.25;
        assert(Pull(Running,A)==17.25);
        Running.Read={};
        assert(!Pull(Running,A));
    }
    assert(Belts==128 && Chains==128);
    Host=std::make_unique<Composer>();
    auto Source=Place(Kind::Switch,-60.),Lamp=Place(Kind::Lamp,20.);
    const auto Start=Read();
    auto Face=[](Vec P){ return Sight{P-Vec{120,0,0},{1,0,0}}; };
    const auto Hand=Grip::Take(Start,Lamp,Face({0,19,137}));
    assert(Hand && !Grip::Take(Start,999,Face({})));
    assert(!Hand->Move(Start,{{0,0,0},{0,1,0}},0,0,0,0));
    auto Shift=Hand->Move(Start,Face({0,24.5,143}),-3,.25,-.1,Tau+.2);
    assert(Shift && Shift->Raw.Pos.Y==25.5 && Shift->Raw.Pos.Z==146.);
    assert(Shift->Raw.Pos.X==30. && std::abs(Shift->Raw.Spin-.2)<1.e-6);
    assert(!Shift->Grid && !Shift->Magnet && !Shift->Angular && !Shift->Surface);
    auto Adjusted=Draft(*Shift);
    assert(Adjusted.Key.Sequence && Tool->Cancel(Adjusted.Key).Status==Result::Cancelled);
    assert(Start.Seen==Read().Seen && Read().Inspect(Lamp).Shape.Pos.Y==20.);
    auto Route=LeadStart::Take(Start,Source,0);
    assert(Route && !LeadStart::Take(Start,Source,2));
    auto AtLamp=Face(Start.Inspect(Lamp).Shape.Post(1));
    auto All=[](Vec){return true;};
    auto End=Route->Aim(Start,AtLamp,All,Draw);
    assert(End && End->Match.Status==Result::Available && End->Connection.B==Lamp && End->Connection.To==1);
    assert(!Route->Aim(Start,AtLamp,[](Vec V){return V.Y<0;},Draw));
    auto Same=Route->Aim(Start,Face(Route->Origin),All,Draw);
    assert(Same && Same->Match.Why==Reason::SamePost);
    ++AccessNow.Binding;
    assert(!Route->Aim(Read(),AtLamp,All,Draw) && !Hand->Move(Read(),AtLamp,0,0,0,0));
    --AccessNow.Binding;
    const auto Lead=Draft(End->Connection);
    assert(Preview(Read(),Read().Seen,Lead,Draw) && Leads==Lead.Lead->Tip-1);
}

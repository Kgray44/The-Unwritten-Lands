#include "LeadRoute.h"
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
}

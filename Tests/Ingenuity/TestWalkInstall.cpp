#include "WalkInstall.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define WALK(X) do {if (!(X)) {std::fprintf(stderr,"WalkInstall %d: %s\\n",__LINE__,#X);std::exit(1);}}while(false)

int main()
{
    const Grant Edit{14,17,Access::Edit},Outside{14,18,Access::Edit};
    auto Store=std::make_unique<Workbench>();
    auto& W=*Store;
    W.Refresh(Edit);
    WALK(W.Act(Edit,W.View.Seen,Operation::Starter).Status==Result::Committed);
    auto Add=[&](Kind K,double X,double Y,double Z)
    {
        auto P=Make(K);P.Pos={X,Y,Z};
        const auto Offer=W.Preview(Edit,W.View.Seen,Placement{P});
        WALK(Offer.State.Status==Result::Preview && W.Submit(Edit,Offer.Key).Status==Result::Committed);
        return Offer.Item;
    };
    Add(Kind::Bearing,35.,135.,142.);
    Add(Kind::Shaft,0.,135.,142.);
    Add(Kind::Drum,-15.,135.,142.);
    Add(Kind::Load,-15.,130.,35.);
    const auto D=Add(Kind::Switch,33.,165.,245.);
    W.Release();
    WalkEnd End;
    const auto& L=W.C.Built;
    const Vec Eye{-150.,154.,155.},Lens{-380.,154.,175.};
    auto Aim=[&](Vec Target,Vec Camera)
    {
        const auto Delta=Target-Camera;
        auto Action=WalkInstall::Aim(W,Outside,Eye,Camera,Delta*(1./Delta.Norm()),End);
        Action.Preview(W,Outside,End);
        return Action;
    };
    auto Use=[&](Vec Target)
    {
        const auto A=Aim(Target,Eye),B=Aim(Target,Lens);
        WALK(A.Same(B) && B.Use(W,Outside,End,85).Status==Result::Committed);
        W.Refresh({});
    };
    const auto Nearby=Aim({33.,110.,85.},Eye);
    WALK(Nearby.Item && Nearby.Mode==WalkInstall::Tool::Upper && !Nearby.PreviewRefused);
    WALK(Nearby.Gate.Status==Result::Rejected && !W.Previewed.Key.Sequence);
    WALK(Nearby.Use(W,Outside,End,85).Status==Result::Rejected && W.C.Network.Lift.Limit<0);
    const auto Seat=Aim({33.,130.,85.},Eye);
    WALK(Seat.SameDraft(Nearby) && !Seat.Same(Nearby));
    auto Changed=Seat;
    ++Changed.Source;
    WALK(!Seat.SameDraft(Changed));
    Use({33.,130.,85.});
    Use({33.,152.,35.});
    const int Bed=W.C.Network.Lift.Bed,Upper=W.C.Network.Lift.Limit;
    WALK(Bed>=0 && Upper>=0 && L.Parts[Bed].Pressed && !L.Parts[Upper].Pressed);
    const auto A=L.Parts[L.Index(D)].Post(1),B=L.Parts[Bed].Post(0);
    Use(A);
    WALK(End.Binding==85 && !L.Wires);
    const auto Final=Aim(B,Eye);
    WALK(!Final.Same(Aim(L.Parts[Bed].Post(1),Eye)));
    WALK(Final.Use(W,{14,19,Access::Edit},End,86).Status==Result::Rejected && !L.Wires);
    End={}; W.ClearDraft();
    WALK(Final.Use(W,Outside,End,86).Status==Result::Rejected && !L.Wires);
    Use(A);
    Use(B);
    WALK(L.Wires==1 && !End.Binding && L.Cables[0].Uses(D,1) && L.Cables[0].Uses(L.Parts[Bed].Id,0));
    WALK(!W.View.Seen.Binding);
    std::puts("On-foot socket selection, separate NC contacts, draft and rejection PASS");
}

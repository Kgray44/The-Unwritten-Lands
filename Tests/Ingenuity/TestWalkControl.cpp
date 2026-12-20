#include "WalkControl.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define WALK(X) do {if (!(X)) {std::fprintf(stderr,"Walk %d: %s\n",__LINE__,#X);std::exit(1);}}while(false)

int main()
{
    auto Store=std::make_unique<Workbench>();
    auto& W=*Store;
    const Grant Edit{11,19,Access::Edit},Touch{11,20,Access::Edit};
    W.Refresh(Edit);
    WALK(W.Act(Edit,W.View.Seen,Operation::Starter).Status==Result::Committed);
    auto Put=[&](Request R)
    {
        const auto P=W.Preview(Edit,W.View.Seen,R);
        WALK(P.State.Status==Result::Preview && W.Submit(Edit,P.Key).Status==Result::Committed);
        return P.Item;
    };
    auto S=Make(Kind::Switch),L=Make(Kind::Lamp);
    S.Pos={33.,55.,205.}; L.Pos={33.,125.,145.};
    const auto Switch=Put(Placement{S}),Lamp=Put(Placement{L});
    Put(Wire{0,8,Switch,0,0});Put(Wire{0,Switch,Lamp,1,0});Put(Wire{0,Lamp,8,1,1});
    W.Release();
    const auto& C=W.C;
    const Vec Eye{-170.,-24.,158.},Camera{-410.,-54.,196.};
    auto At=[&](Vec Target,Vec From,Vec Lens)
    {
        const auto D=Target-Lens;
        return WalkControl::Query(W,Touch,From,Lens,D*(1./D.Norm()));
    };
    auto Use=[&](WalkControl Q)
    {
        WALK(Q.Same(Q) && W.Act(Touch,Detail::Mark(Touch,C),Q.Op,Q.Item).Status==Result::Committed);
        W.Refresh({});
    };
    const Vec Lever{26.,55.,211.},Grip{-29.,-69.3,142.};
    const auto Toggle=At(Lever,Eye,Eye);
    WALK(Toggle.Item==Switch && At(Lever,Eye,Camera).Item==Switch);
    WALK(!At(S.Post(1),Eye,Eye).Item && !At(Lever,{-370.,0.,170.},Camera).Item);
    WALK(!At(Lever,Eye,{120.,0.,166.}).Item && !At(Grip,{-340.,0.,165.},Camera).Item);
    Use(Toggle);
    WALK(!Toggle.Same(At(Lever,Eye,Eye)));
    for (int I=0;I<90;++I) W.Advance({},1./120.);
    WALK(!Toggle.Same(At(Lever,Eye,Eye)) && C.Built.Parts[C.Built.Index(Switch)].Closed);
    const auto Handle=At(Grip,Eye,Camera);
    WALK(Handle.Op==Operation::Crank && Handle.Item==C.Built.Parts[C.Network.Root].Id);
    Use(Handle);
    for (int I=0;I<300;++I) W.Advance({},1./120.);
    WALK(C.Power.Turning && C.Power.OutputW>0. && W.View.Read.Status!=Result::Available);
    const auto& Crank=C.Built.Parts[C.Network.Root];
    const Vec Now=Crank.Pos-Crank.Axis()*2.1+(Crank.Side()*std::cos(Crank.Spin)+Crank.Up()*std::sin(Crank.Spin))*15.7;
    const auto Stop=At(Now,Eye,Eye);
    WALK(!Handle.Same(Stop) && Stop.WasTurning);
    Use(Stop);
    for (int I=0;I<240;++I) W.Advance({},1./120.);
    WALK(!C.Power.Turning && C.Power.OutputW==0. && C.Power.LightJ>0.);
    std::printf("outside crank, switch, brake and sight PASS %.6f lamp J\n",C.Power.LightJ);
}

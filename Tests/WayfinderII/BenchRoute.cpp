#include "PartsTray.h"
#include "LeadRoute.h"
#include "WorkshopDrive.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace WayfinderII::Jig;
using namespace Ingenuity::Forge::Spatial;
using namespace Ingenuity::Forge;
struct OpenBench
{
    Grant G{2,6,Access::Edit};
    Workbench W;
    Vec Eye{-590.,0.,163.};
    const Snapshot& Read() const {return W.View;}
    Proposal Preview(Stamp S,const Request& R) {return W.Preview(G,S,R);}
    Reply Submit(Token T) {return W.Submit(G,T);}
    Reply Cancel(Token T) {return W.Cancel(T);}
    bool Clear(Vec Point) const
    {
        auto Delta=Point-Eye;
        const double Depth=Delta.Norm();
        const auto& L=W.C.Built;
        for (int I=0;I<L.Count;++I)
        {
            const auto& P=L.Parts[I];
            if (P.Terminal() && ((P.Post(0)-Point).Norm()<.01 || (P.Post(1)-Point).Norm()<.01)) continue;
            const double T=SurfaceHit(Eye,Delta*(1./Depth),P);
            if (T>0. && T<Depth-.1) return false;
        }
        return true;
    }
    bool Visible(Id Item) const
    {
        const auto& L=W.C.Built;
        const auto& P=L.Parts[L.Index(Item)];
        for (const auto& Offset:{Vec{},P.Up(),P.Side(),P.Up()*-1.,P.Side()*-1.})
            if (Nearest(L,Eye,P.Pos+Offset*(.94*P.Radius)-Eye).Item==Item) return true;
        return false;
    }
    Id Place(Kind Type,Vec Point)
    {
        PartsTray Tray;
        for (int I=0;I<TrayLayout::Count;++I) if (Catalog[I]==Type) Tray.Select(I);
        Tray.Press(Read());
        CarriedPart PartInHand;
        assert(PartInHand.Lift(Read(),*this,Tray));
        const auto Trial=PartInHand.Aim(Read(),*this,{Eye,Point-Eye});
        assert(Trial.Status==Result::Preview);
        const auto* VisiblePart=PartInHand.Show(Read(),*this);
        assert(VisiblePart && VisiblePart->Ghost && Clear(VisiblePart->Ghost->Pos));
        assert((VisiblePart->Ghost->Pos-Point).Norm()<.01);
        const Id Item=VisiblePart->Item;
        assert(PartInHand.Confirm(Read(),*this,VisiblePart->Key).Status==Result::Committed);
        return Item;
    }
    void WirePosts(Id A,int From,Id B,int To)
    {
        LeadRoute Route;
        auto Pick=[&](Id Item,int Pin){
            const auto V=Read().Inspect(Item).Shape.Post(Pin);
            const auto Target=Nearest(W.C.Built,Eye,V-Eye);
            assert(Target.Item==Item && Target.Pin==Pin && Clear(V) && Visible(Item));
            return Route.Pick(Read(),*this,Target.Item,Target.Pin);
        };
        assert(Pick(A,From).Status==Result::Available);
        assert(Pick(B,To).Status==Result::Preview);
        const auto* Lead=Route.Show(Read(),*this,{Eye,{1,0,0}},[](Vec,Vec,Trace){});
        int Count=0;
        assert(Lead && WayfinderII::Jig::Preview(Read(),Read().Seen,*Lead,[&](Vec,Vec,Trace){++Count;}) && Count);
        assert(Route.Confirm(Read(),*this,Lead->Key).Status==Result::Committed);
    }
};
int main()
{
    auto Stand=std::make_unique<OpenBench>();
    auto& B=*Stand;
    auto& W=B.W;
    W.Refresh(B.G);
    auto Use=[&](Operation Op,Id Item=0){
        assert(W.Can(B.G,B.Read().Seen,Op,Item).Status==Result::Available);
        assert(W.Act(B.G,B.Read().Seen,Op,Item).Status==Result::Committed);
    };
    Use(Operation::Starter);
    const auto Generator=B.Read().Installed.Parts[7].Id;
    const auto Switch=B.Place(Kind::Switch,{33.,55.,205.});
    const auto Lamp=B.Place(Kind::Lamp,{33.,125.,145.});
    B.WirePosts(Generator,0,Switch,0);
    B.WirePosts(Switch,1,Lamp,0);
    B.WirePosts(Lamp,1,Generator,1);
    Use(Operation::Crank);
    for (int I=0;I<120;++I) W.Advance(B.G,1./60.);
    assert(*B.Read().Inspect(Lamp).Measures.LampW==0.);
    Use(Operation::Switch,Switch);
    for (int I=0;I<180;++I) W.Advance(B.G,1./60.);
    const double Watts=*B.Read().Inspect(Lamp).Measures.LampW;
    assert(Watts>1.);
    W.Release();
    for (int I=0;I<30;++I) W.Advance({},1./60.);
    std::printf("Three leads, lamp %.3f W, after release %.3f W\n",Watts,W.C.Power.OutputW);
    assert(W.C.Power.OutputW>0.);
}

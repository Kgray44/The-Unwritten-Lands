#include "PartsTray.h"
#include "WinchGuide.h"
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
// Exercise tray release, the actual suggestion, shaft phasing, terminal
// picking and measured lift. Keep the original lamp route independent.
static void GuidedWinchRoute()
{
    auto Host=std::make_unique<OpenBench>();
    auto& B=*Host;
    auto& W=B.W;
    W.Refresh(B.G);
    auto Act=[&](Operation Op,Id Item=0){
        assert(W.Act(B.G,B.Read().Seen,Op,Item).Status==Result::Committed);
    };
    auto Advance=[&](int N){for (int I=0;I<N;++I) W.Advance(B.G,1./60.);};
    auto Toggle=[&](Id Item){Act(Operation::Switch,Item);Advance(60);};
    auto Fit=[&](Kind K,double X,double Y,double Z,int Teeth=0){
        const auto& S=B.Read();
        PartsTray Tray;
        for (int I=0;I<TrayLayout::Count;++I) if (Catalog[I]==K) Tray.Select(I);
        Tray.Press(S);
        CarriedPart Hand;
        const auto Blank=WinchBlank(S,true,K);
        assert(!WinchBlank(S,false,K).Teeth && Blank.Teeth==Teeth);
        assert(Hand.Lift(S,B,Tray,Blank));
        assert(Hand.Settings().Raw.Type==K);
        if (Teeth) assert(Hand.Settings().Raw.Teeth.Count==Teeth);
        const Vec Target{X,Y,Z};
        // Start a little off the tangent to exercise the real station snap.
        const bool Offset=K==Kind::Load || K==Kind::Limit || K==Kind::Shaft ||
            (K==Kind::Bearing && Y==135.);
        const auto Aim=Target+Vec{0.,Offset ? -3. : 0.,0.};
        if (Blank.Bearing)
        {
            Hand.Aim(S,B,{B.Eye,Aim-B.Eye},true);
            assert(!Hand.GuidedBearing() && (Hand.Settings().Raw.Pos-Aim).Norm()<.01);
        }
        if (K==Kind::Load || K==Kind::Limit)
        {
            const double XDir=K==Kind::Load ? .26723837607825696 : .5976251469755212;
            const auto D=(Aim-B.Eye)*(XDir/(X-B.Eye.X));
            Hand.Aim(S,B,{B.Eye,D});
            assert(Hand.Settings().Raw.Pos.X==X);
        }
        const auto R=Hand.Aim(S,B,{B.Eye,Aim-B.Eye});
        if (R.Status!=Result::Preview) std::fprintf(stderr,"Fit %s: %s\n",Name(K),R.Detail);
        assert(R.Status==Result::Preview);
        const auto* Offer=Hand.Show(S,B);
        assert(Offer && Offer->Ghost && (Offer->Ghost->Pos-Target).Norm()<.01);
        assert(StockVisible(S,*Offer,[&](Vec P){return B.Clear(P);}));
        const auto IdNow=Offer->Item;
        assert(Hand.Confirm(S,B,Offer->Key).Status==Result::Committed);
        return IdNow;
    };
    Act(Operation::Starter);
    const Id Gen=B.Read().Installed.Parts[7].Id;
    const Id Charge=Fit(Kind::Switch,33.,25.,232.);
    const Id Pack=Fit(Kind::Battery,33.,65.,198.);
    B.WirePosts(Gen,0,Charge,0);
    B.WirePosts(Charge,1,Pack,0);
    B.WirePosts(Pack,1,Gen,1);
    Toggle(Charge);
    Act(Operation::Crank);
    Advance(3600);
    Toggle(Charge);
    Act(Operation::Crank);
    Advance(120);
    const auto* Cell=BatteryReading(B.Read(),Pack);
    assert(Cell && Cell->StoredJ && *Cell->StoredJ>0.);
    Fit(Kind::Bearing,35.,195.,142.);
    Fit(Kind::Shaft,0.,195.,142.);
    const Id Motor=Fit(Kind::Motor,-27.,195.,142.);
    const auto Small=Fit(Kind::Gear,26.,195.,142.,20);
    Fit(Kind::Bearing,35.,135.,142.);
    Fit(Kind::Shaft,0.,135.,142.);
    const auto Large=Fit(Kind::Gear,26.,135.,142.,40);
    assert(Compare(B.Read().Inspect(Small).Shape,B.Read().Inspect(Large).Shape).Connected());
    const Id Barrel=Fit(Kind::Drum,-15.,135.,142.);
    const Id Load=Fit(Kind::Load,-15.,130.,35.);
    const Id Stop=Fit(Kind::Limit,33.,130.,85.);
    const Id Run=Fit(Kind::Switch,33.,112.,215.);
    B.WirePosts(Pack,0,Run,0);
    B.WirePosts(Run,1,Stop,0);
    B.WirePosts(Stop,1,Motor,0);
    B.WirePosts(Motor,1,Pack,1);
    auto Dial=[&](int Direction){
        const auto* D=HoistReading(B.Read(),Barrel);
        assert(D && D->Owner==Barrel && D->DrumRatio && std::abs(*D->DrumRatio+.5)<1.e-6);
        assert(D->StartNm && *D->StartNm>0. && D->LineW && D->TensionN && D->LineMps);
        assert(std::abs(*D->LineW-(*D->TensionN)*(*D->LineMps))<1.e-7);
        if (Direction)
        {
            assert(D->DriveNm && *D->DriveNm*Direction>0.);
            assert(*D->LineW*Direction>0.);
        }
        else assert(!D->DriveNm && *D->LineW==0.);
        assert(!B.Read().Inspect(Load).Measures.StartNm && !B.Read().Inspect(Stop).Measures.LineW);
    };
    auto RunToStop=[&](int Direction){
        Dial(0);
        Act(Operation::Switch,Run);
        bool SeenPower=false;
        for (int I=0;I<23*60;++I)
        {
            Advance(1);
            const auto* D=HoistReading(B.Read(),Barrel);
            assert(D && D->LineW);
            if (!SeenPower && D->DriveNm && *D->LineW*Direction>0.)
            {
                Dial(Direction);
                SeenPower=true;
            }
        }
        assert(SeenPower);
    };
    RunToStop(1);
    assert(B.Read().Inspect(Stop).Shape.Pressed);
    Dial(0);
    Toggle(Run);
    const auto* ReadingNow=HoistReading(B.Read(),Load);
    assert(ReadingNow && ReadingNow->HeightM && *ReadingNow->HeightM>0.);
    const auto Top=*ReadingNow->HeightM;
    Advance(60);
    assert(HoistReading(B.Read(),Load)->HeightM==Top);
    for (int I=0;I<3;++I) Act(Operation::Remove,B.Read().Installed.Cables[4].Id);
    B.WirePosts(Run,1,Motor,1);
    B.WirePosts(Motor,0,Pack,1);
    RunToStop(-1);
    Toggle(Run);
    Dial(0);
    assert(HoistReading(B.Read(),Load)->HeightM==0.);
}
int main()
{
    GuidedWinchRoute();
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

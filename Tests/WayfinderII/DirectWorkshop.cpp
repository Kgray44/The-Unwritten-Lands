#include "../../Source/UnwrittenLands/UI/WayfinderII/PartsTray.h"
#include "../../Source/UnwrittenLands/UI/WayfinderII/LeadRoute.h"
#include "../../Source/UnwrittenLands/Engineering/WorkshopDrive.h"
#include <cassert>
#include <memory>

namespace
{
using namespace WayfinderII::Jig;
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

constexpr bool ClickOrMove()
{
    PointerPull P;
    P.Begin(1280.,720.);
    P.Motion(3.,4.);
    if (P.Dragging() || P.Drop()) return false;
    P.Motion(8.,0.);
    P.Motion(0.,0.);
    if (!P.StartMove() || P.StartMove() || !P.Drop() || P.Drop()) return false;
    P.Cancel();
    if (P.Held() || P.Released()) return false;
    P.Begin(3840.,2160.);
    P.Motion(16.,0.);
    if (P.Dragging()) return false;
    P.Motion(20.,20.);
    if (!P.StartMove()) return false;
    P.Cancel();
    return !P.Drop();
}
static_assert(ClickOrMove());

struct Bench
{
    Grant G{33,2,Access::Edit};
    Composer C;
    Knife K;
    Editor E;
    int Calls=0;
    bool Blocked=false;
    bool Visible(Id Part) const { return C.Built.Index(Part)>=0; }
    bool Clear(Vec) const { return !Blocked; }
    Snapshot Read() const { return Observe(G,C,K); }
    Proposal Preview(Stamp Seen,const Request& R) {return E.Preview(G,C,K,Seen,R);}
    Reply Submit(Token T) {++Calls;return E.Commit(G,C,K,T);}
    Reply Cancel(Token T) {return E.Cancel(T);}
    Sight Ray(Vec Point) const {return {Point-Vec{100,0,0},{1,0,0}};}
    Id Place(Kind Type,double Y)
    {
        PartsTray Tray;
        for (int I=0;I<TrayLayout::Count;++I)
            if (Catalog[I]==Type) Tray.Select(I);
        const auto View=Read();
        Tray.Press(View);
        CarriedPart Held;
        assert(Held.Lift(View,*this,Tray));
        const Vec Point{33.,Y,140.};
        assert(Held.Aim(View,*this,Ray(Point)).Status==Result::Preview);
        const auto* P=Held.Show(View,*this);
        assert(P && P->Ghost && !Held.Moving());
        const auto Key=P->Key;
        const auto Item=P->Item;
        assert(Held.Confirm(View,*this,Key).Status==Result::Committed);
        assert(Held.Confirm(View,*this,Key).Status==Result::Rejected);
        return Item;
    }
};

void Seat(Kind Type,bool Pulley)
{
    auto H=std::make_unique<Bench>();
    auto& L=H->C.Built;
    auto Axle=Make(Kind::Shaft);
    Axle.Pos={0.,0.,140.};
    assert(L.Put(Axle));
    if (Pulley)
    {
        auto Wheel=Make(Kind::Pulley);
        Wheel.Pos=Axle.Pos;
        assert(L.Put(Wheel));
    }
    const auto S=H->Read();
    PartsTray Tray;
    for (int I=0;I<TrayLayout::Count;++I)
        if (Catalog[I]==Type) Tray.Select(I);
    Tray.Press(S);
    CarriedPart Held;
    assert(Held.Lift(S,*H,Tray));
    const Vec Eye{-590.,0.,163.};
    const auto Aim=Axle.Pos+Vec{0.,3.,0.};
    assert(Held.Aim(S,*H,Sight{Eye,(Aim-Eye)*(1./(Aim-Eye).Norm())}).Status==Result::Preview);
    const auto& Trial=*Held.Show(S,*H);
    assert(Trial.Ghost && Trial.Key.Sequence && Trial.SnapCount==1 && Compare(Axle,*Trial.Ghost).Connected());
    if (Pulley && Type==Kind::Flywheel) assert(std::abs(Trial.Ghost->Pos.X)>9.);
    auto Clear=[&](Vec V)
    {
        const auto Delta=V-Eye;
        for (int I=0;I<L.Count;++I)
        {
            const double Depth=SurfaceHit(Eye,Delta*(1./Delta.Norm()),L.Parts[I]);
            if (Depth>0. && Depth<Delta.Norm()-.1) return false;
        }
        return true;
    };
    assert(!Clear(Trial.Ghost->Pos));
    assert(StockVisible(S,Trial,Clear));
    assert(!StockVisible(S,Trial,[](Vec){return false;}));
    auto Unattached=Trial;
    Unattached.Neighbours.Count=0;
    assert(!StockVisible(S,Unattached,Clear));
    const auto T=Trial.Key;
    assert(Held.Confirm(S,*H,T).Status==Result::Committed && H->Calls==1);
    assert(Held.Confirm(S,*H,T).Status==Result::Rejected && H->Calls==1);
    assert(Compare(L.Parts[L.Count-1],L.Parts[0]).Connected());
}

void Run()
{
    for (auto Type:{Kind::Flywheel,Kind::Crank,Kind::Motor})
        for (bool Pulley:{false,true}) Seat(Type,Pulley);
    auto Rig=std::make_unique<Bench>();
    auto& H=*Rig;
    const Id A=H.Place(Kind::Switch,-60.),B=H.Place(Kind::Lamp,40.);
    auto View=H.Read();
    const auto Home=View.Inspect(A).Shape.Pos;
    const Vec Offset{0.,5.,2.},Delta{0.,12.,4.};
    auto Grab=Grip::Take(View,A,H.Ray(Home+Offset));
    assert(Grab && H.Calls==2);
    CarriedPart Hand;
    assert(Hand.Take(View,H,*Grab));
    const auto Ray=H.Ray(Home+Offset+Delta);
    assert(Hand.Aim(View,H,Ray).Status==Result::Preview);
    assert((Hand.Settings().Raw.Pos-Home-Delta).Norm()<1.e-8);
    const auto First=Hand.Show(View,H)->Key;
    Hand.Adjust(View,H,Adjustment::Grid,1);
    Hand.Aim(View,H,Ray,true);
    assert(Hand.Unguided() && !Hand.Settings().Grid);
    Hand.Aim(View,H,Ray,false);
    assert(!Hand.Unguided() && Hand.Settings().Grid);
    assert(Hand.Confirm(View,H,First).Status==Result::Rejected);
    Hand.Cancel(H);
    assert(H.Calls==2 && (H.Read().Inspect(A).Shape.Pos-Home).Norm()==0.);
    assert(Hand.Take(View,H,*Grab));
    Hand.Aim(View,H,Ray);
    const auto Key=Hand.Show(View,H)->Key;
    assert(Hand.Confirm(View,H,Key).Status==Result::Committed);
    View=H.Read();
    assert(!Hand.Take(View,H,*Grab));
    assert((View.Inspect(A).Shape.Pos-Home-Delta).Norm()<1.e-8);

    LeadRoute Lead;
    assert(Lead.Pick(View,H,A,0).Status==Result::Available);
    assert(Lead.Follow(View,H,B,0).Status==Result::Preview);
    const auto Paint=[](Vec,Vec,Trace){};
    const auto Old=Lead.Show(View,H,Ray,Paint)->Key;
    Lead.Follow(View,H,0,-1);
    assert(!Lead.Paired() && Lead.IsSource(A,0));
    assert(Lead.Follow(View,H,B,1).Status==Result::Preview);
    assert(Lead.EndsAt(B,1) && !Lead.EndsAt(B,0));
    assert(Lead.Confirm(View,H,Old).Status==Result::Rejected);
    const auto New=Lead.Show(View,H,Ray,Paint)->Key;
    H.Blocked=true;
    assert(Lead.Confirm(View,H,New).Status==Result::Rejected && !Lead.Started());
    H.Blocked=false;
    assert(H.Calls==3 && H.C.Built.Wires==0);
    Lead.Pick(View,H,A,0);
    assert(Lead.Follow(View,H,B,1).Status==Result::Preview);
    const auto Fresh=Lead.Show(View,H,Ray,Paint)->Key;
    assert(Lead.Confirm(View,H,Fresh).Status==Result::Committed);
    assert(H.Calls==4 && H.C.Built.Wires==1);
    assert(Lead.Confirm(View,H,Fresh).Status==Result::Rejected && H.Calls==4);
    View=H.Read();
    const auto Installed=View.Installed.Cables[0];
    const auto Lamp=View.Inspect(B).Shape.Pos;
    auto LampGrip=Grip::Take(View,B,H.Ray(Lamp));
    assert(LampGrip && Hand.Take(View,H,*LampGrip));
    assert(Hand.Aim(View,H,H.Ray(Lamp-Vec{0.,2.,0.})).Status==Result::Preview);
    const auto Move=Hand.Show(View,H)->Key;
    assert(Hand.Confirm(View,H,Move).Status==Result::Committed);
    View=H.Read();
    const auto& Kept=View.Installed.Cables[0];
    assert(View.Installed.Wires==1 && Kept.A==A && Kept.B==B && Kept.CutCm==Installed.CutCm);
    LampGrip=Grip::Take(View,B,H.Ray(Lamp));
    assert(LampGrip && Hand.Take(View,H,*LampGrip));
    assert(Hand.Aim(View,H,H.Ray(Lamp+Vec{0.,100.,0.})).Status==Result::Rejected);
    Hand.Cancel(H);
    assert(H.Calls==5 && H.Read().Installed.Wires==1);
    assert((H.Read().Inspect(B).Shape.Pos-View.Inspect(B).Shape.Pos).Norm()==0.);
}
}
int main() { Run(); }

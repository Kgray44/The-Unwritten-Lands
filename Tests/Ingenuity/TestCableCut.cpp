#include "CableCut.h"
#include "CableCircuit.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace F=Ingenuity::Forge;
namespace C=F::Cable;
namespace K=C::Cutter;
using P=Ingenuity::Flex::Point;
#define EXPECT_CUT(X) do { if (!(X)) { std::fprintf(stderr,"Cutter %d: %s\n",__LINE__,#X);std::exit(1); } } while(false)

struct Survey
{
    bool Current(const C::Support& S) const {return S.Id && S.Revision==1;}
    bool Current(const C::Surface& S) const {return Current(S.Mount);}
    bool FreeTip(const C::Pivot& Tip) const {return Tip.Hanging && Tip.At.Z>0.;}
    bool Clear(P A,P B,double R) const {return std::min(A.Z,B.Z)>=R-1.e-6;}
    double SpliceCm(int,int,P) const {return 32.;}
    double MeasureCm(const C::Support& Bank,int N,const F::Part& Body,int Pin) const
    {
        const auto End=Body.Post(Pin);
        return (P{End.X,End.Y,End.Z}-Bank.At).Size()+N;
    }
};

static void Split(C::Path::Material Stock)
{
    Survey Site;
    C::Path Run{};
    Run.Stock=Stock; Run.Count=3; Run.Ticket=100; Run.Revision=7;
    const double Radius=Run.RadiusCm();
    auto Foot=[&](int Node,double Y,bool Tree,C::Pivot& Tip)
    {
        return C::Seat({{K::Key(Node),1,{0.,Y,0.}},{0.,0.,1.},Tree},Radius,Tip);
    };
    for (int I=0;I<4;++I) EXPECT_CUT(Foot(I+1,I*100.,I==0 || I==3,Run.Pins[I]));
    Run.LengthCm[0]=Run.LengthCm[2]=(Run.Pins[1].At-Run.Pins[0].At).Size();
    Run.LengthCm[1]=120.;
    EXPECT_CUT(Run.Check(Site) && K::Clips(Run)==2 && std::abs(K::Slack(Run)-20.)<1.e-7);
    std::array<Ingenuity::Flex::Span<12>,3> Shape{};
    for (int I=0;I<3;++I) EXPECT_CUT(Run.Seed(I,Shape[I]));
    C::Drag Pick;
    EXPECT_CUT(Pick.PressWorld(Run,Shape,Shape[1].Nodes[6],1.));
    const auto Hit=*Pick.Selection();
    K::Interval D;
    EXPECT_CUT(K::Locate(Run,Hit,D) && D.Span==1 && std::abs(D.LeftCm-60.)<1.e-6);
    C::Path Left,Right;
    auto Seat=[&](int Side,P At,const C::Pivot&,double,C::Pivot& Tip)
    {return Foot(11+Side,At.Y+(Side ? 2. : -2.),false,Tip);};
    auto Block=[](int,P,const C::Pivot&,double,C::Pivot&){return false;};
    EXPECT_CUT(!K::Divide(Run,Hit,101,102,Block,Left,Right) && !Left.Count && !Right.Count);
    EXPECT_CUT(!K::Divide(Run,Hit,101,101,Seat,Left,Right));
    EXPECT_CUT(K::Divide(Run,Hit,101,102,Seat,Left,Right));
    EXPECT_CUT(Left.Valid() && Right.Valid() && Left.Stock==Stock && Right.Stock==Stock);
    EXPECT_CUT(Left.Count==2 && Right.Count==2 && K::Clips(Left)==1 && K::Clips(Right)==1);
    EXPECT_CUT(Left.Pins[0]==Run.Pins[0] && Right.Pins[2]==Run.Pins[3]);
    EXPECT_CUT(std::abs(Left.TotalCm()+Right.TotalCm()-Run.TotalCm())<1.e-7);
    EXPECT_CUT(std::abs(Left.TotalCm()-D.PaidCm)<1.e-7);
    C::Ends Original,A,B;
    EXPECT_CUT(Original.Lay(100,Run,Site) && A.Lay(101,Left,Site) && B.Lay(102,Right,Site));
    F::Layout L;
    const auto Cell=L.Next;
    auto Pack=F::Make(F::Kind::Battery);
    Pack.Pos.Y=-40.;
    EXPECT_CUT(L.Put(Pack));
    const auto Lamp=L.Next;
    auto Bulb=F::Make(F::Kind::Lamp);
    Bulb.Pos.Y=40.;
    EXPECT_CUT(L.Put(Bulb));
    for (int I=1;I<=Original.Count();++I)
    {
        const int Pin=(I-1)%2;
        EXPECT_CUT(Original.Set(Original.Seen(),L,0,I,Cell,Pin,Site));
        EXPECT_CUT(Original.Set(Original.Seen(),L,1,I,Lamp,Pin,Site));
        EXPECT_CUT(A.Set(A.Seen(),L,0,I,Cell,Pin,Site));
        EXPECT_CUT(B.Set(B.Seen(),L,1,I,Lamp,Pin,Site));
        EXPECT_CUT(!A.Read(1,I)->PartId && !B.Read(0,I)->PartId && A.Gauge(I)==Original.Gauge(I));
        EXPECT_CUT(std::abs(A.CutCm(I)+B.CutCm(I)-Original.CutCm(I))<1.e-6);
    }
    std::array<F::Wire,6> Links{};
    int Count=0;
    EXPECT_CUT(C::Collect(Original,L,Site,Links,Count) && Count==Original.Count());
    EXPECT_CUT(C::Collect(A,L,Site,Links,Count) && Count==0);
    EXPECT_CUT(C::Collect(B,L,Site,Links,Count) && Count==0);
    // Rejoin only the newly exposed tips. Keep each outer post, and
    // account for both measured tails once in the complete circuit.
    {
        auto First=A,Second=B;
        const auto Hub=(Left.Pins[Left.Count].At+Right.Pins[0].At)*.5+P{0.,0.,4.};
        for (int I=1;I<=Original.Count();++I)
        {
            const auto Node=F::JointBase+I;
            EXPECT_CUT(First.Join(First.Seen(),1,I,Node,Hub,Site));
            EXPECT_CUT(Second.Join(Second.Seen(),0,I,Node,Hub,Site));
            EXPECT_CUT(First.Read(0,I)->PartId==Cell && Second.Read(1,I)->PartId==Lamp);
            EXPECT_CUT(std::abs(First.CutCm(I)+Second.CutCm(I)-Original.CutCm(I)-64.)<1.e-6);
        }
        EXPECT_CUT(C::Collect(First,L,Site,Links,Count) && Count==Original.Count());
        for (int I=0;I<Count;++I) EXPECT_CUT(Links[I].B==F::JointBase+I+1);
        EXPECT_CUT(C::Collect(Second,L,Site,Links,Count) && Count==Original.Count());
        for (int I=0;I<Count;++I) EXPECT_CUT(Links[I].A==F::JointBase+I+1);
    }
    K::Quote Ask;
    EXPECT_CUT(!Ask.Spend(8,111,B));
    Ask.Arm(8,111,A);
    EXPECT_CUT(!Ask.Spend(8,112,B) && !Ask.Spend(8,112,A));
    Ask.Arm(8,111,A);
    EXPECT_CUT(!Ask.Spend(9,112,A));
    Ask.Arm(8,111,A);
    EXPECT_CUT(!Ask.Spend(8,712,A));
    Ask.Arm(8,111,A);
    EXPECT_CUT(A.Set(A.Seen(),L,1,1,Lamp,0,Site) && !Ask.Spend(8,112,A));
    EXPECT_CUT(C::Collect(A,L,Site,Links,Count) && Count==1);
    Ask.Arm(8,121,B);
    const auto Surviving=A.Seen();
    EXPECT_CUT(Ask.Cm==B.LengthCm() && Ask.Owned==1 && Ask.Spend(8,122,B));
    EXPECT_CUT(!Ask.Spend(8,122,B) && Surviving==A.Seen() && K::Clips(*A.Routed())==1);
    auto Bad=Hit;
    Bad.Fraction=std::numeric_limits<double>::quiet_NaN();
    EXPECT_CUT(!K::Locate(Run,Bad,D));
    EXPECT_CUT(!K::Locate(Run,{0,0,0.,Run.Pins[0].At},D));
    EXPECT_CUT(K::Divide(Run,{0,11,1.,Run.Pins[1].At},103,104,Seat,Left,Right));
    EXPECT_CUT(Left.Count==1 && Right.Count==2 && K::Clips(Left)+K::Clips(Right)==2);
    std::printf("Cores %d original %.8f cm pieces %.8f %.8f cm clips %d + %d\n",
        Original.Count(),Original.LengthCm(),A.LengthCm(),B.LengthCm(),K::Clips(*A.Routed()),K::Clips(*B.Routed()));
}

int main()
{
    Split(F::Copper::Grade::Fine);
    C::Recipe Harness;
    EXPECT_CUT(Harness.Set(0,{C::Colour::Orange,F::Copper::Grade::Heavy}));
    Split(Harness);
    for (int I=2;I<6;++I) EXPECT_CUT(Harness.Add({C::Colour(I),F::Copper::Grade::Fine}));
    Split(Harness);
    C::Path Bridge{};
    Bridge.Count=1; Bridge.Ticket=30; Bridge.Revision=1; Bridge.LengthCm[0]=110.;
    for (int I=0;I<=1;++I)
        EXPECT_CUT(C::Seat({{K::Key(I+1),1,{0.,100.*I,180.}},{1.,0.,0.},true},Bridge.RadiusCm(),Bridge.Pins[I]));
    auto Hang=[](int Side,P,const C::Pivot& Fix,double Paid,C::Pivot& Tip)
    {
        const P Down=Fix.At-P{0.,0.,Paid};
        Tip={{{K::Key(41+Side),0,Down},{0.,0.,1.},false},Down,false,true};
        return true;
    };
    C::Path Left,Right;
    Survey Site;
    EXPECT_CUT(K::Divide(Bridge,{0,6,0.,{1.,50.,165.}},31,32,Hang,Left,Right));
    EXPECT_CUT(Left.Check(Site) && Right.Check(Site) && K::Clips(Left)==1 && K::Clips(Right)==1);
    Left.Pins[1].At.X+=.1;
    EXPECT_CUT(!Left.Valid());
}

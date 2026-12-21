#include "CableEnds.h"
#include "StorageDC.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Cable;
using Ingenuity::Flex::Point;
#define END_CHECK(X) do { if (!(X)) { std::fprintf(stderr,"CableEnds %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)
static bool Close(double A,double B) {return std::abs(A-B)<1.e-8;}

struct Fixture
{
    Support A{11,1,{14.,-40.,140.}},B{13,1,{14.,40.,140.}};
    Ends Panel;
    std::uint64_t CableId=319;
    bool Blocked=false;
    bool Current(const Support& S) const {return S==A || S==B;}
    bool Clear(Point P,Point Q,double Radius) const {return std::min(P.Z,Q.Z)>Radius;}
    bool Install(std::uint64_t Ticket,const Run& Cut)
    {
        return Ticket==1 && Panel.Lay(CableId,Cut,*this);
    }
    double MeasureCm(const Support& S,int Number,const Part& P,int Pin) const
    {
        if (Blocked) return -1.;
        const Vec V=P.Post(Pin);
        const Point Tip{V.X,V.Y,V.Z};
        const Point Bend=(S.At+Tip)*.5+Point{0.,0.,(S==A ? 3. : 4.)*Number};
        return (Bend-S.At).Size()+(Tip-Bend).Size();
    }
};

int main()
{
    using namespace Ingenuity::Forge::Copper;
    Fixture F;
    auto& E=F.Panel;
    Recipe Spec;
    END_CHECK(Spec.Set(0,{Colour::Red,Grade::Fine}) && Spec.Set(1,{Colour::Blue,Grade::Heavy}));
    const Recipe Pair=Spec;
    for (int I=2;I<6;++I) END_CHECK(Spec.Add({Colour(I),Grade::Standard}));
    Roll Spool(Spec,200.);
    // The walked jacket is two 50 cm segments. Supports are only 80 cm apart.
    END_CHECK(Spool.Begin(1,F.A,F) && Spool.Walk(1,{14.,0.,110.},F) && Spool.Finish(1,F.B,F));
    END_CHECK(Close(E.LengthCm(),100.) && Close(Spool.RemainingCm(),100.));
    END_CHECK(E.Stock()==Spec && Spec.Remove(0) && E.Stock().Cores[0]==Pair.Cores[0]);
    END_CHECK(E.Stock().Count==6 && E.Bank(0) && *E.Bank(0)==F.A && !E.Bank(2));
    END_CHECK(!E.Read(0,0) && !E.Read(1,7) && E.Read(1,6) && !E.Read(1,6)->PartId);
    Layout L;
    Fixture Other;
    Other.CableId=320;
    Other.A={21,1,{14.,-40.,180.}};
    Other.B={23,1,{14.,40.,180.}};
    Roll PairRoll(Pair,80.);
    END_CHECK(PairRoll.Begin(1,Other.A,Other) && PairRoll.Walk(1,{14.,0.,180.},Other) &&
        PairRoll.Finish(1,Other.B,Other));
    END_CHECK(Other.Panel.Stock()==Pair && !Other.Panel.Read(1,3));
    auto Add=[&](Kind K,double Y)
    {
        auto P=Make(K);
        P.Pos.Y=Y;
        const auto Id=L.Next;
        END_CHECK(L.Put(P));
        return Id;
    };
    const auto Gear=Add(Kind::Gear,-160.),Cell=Add(Kind::Battery,-40.),Bulb=Add(Kind::Lamp,40.);
    const Stamp Start=E.Seen();
    END_CHECK(Other.Panel.Seen().Revision==Start.Revision && !E.Set(Other.Panel.Seen(),L,0,1,Cell,0,F));
    END_CHECK(Start.Id==319 && !E.Set(Start,L,0,1,Gear,0,F));
    END_CHECK(!E.Set(Start,L,0,1,Cell,2,F) && !E.Set(Start,L,2,1,Cell,0,F));
    END_CHECK(!E.Set(Start,L,0,7,Cell,0,F) && !E.Set(Start,L,1,1,L.Next,0,F));
    F.Blocked=true;
    END_CHECK(!E.Set(Start,L,0,1,Cell,0,F) && E.Seen()==Start);
    F.Blocked=false;
    END_CHECK(E.Set(Start,L,0,1,Cell,0,F) && !E.Set(Start,L,1,1,Bulb,0,F));
    END_CHECK(!E.Set(E.Seen(),L,1,1,Cell,0,F) && !E.Set(E.Seen(),L,0,1,Cell,1,F));
    END_CHECK(E.Set(E.Seen(),L,1,1,Bulb,0,F));
    END_CHECK(E.Set(E.Seen(),L,0,2,Cell,1,F) && E.Set(E.Seen(),L,1,2,Bulb,1,F));
    END_CHECK(Close(E.Read(0,1)->LengthCm,2.*std::sqrt(50.)));
    END_CHECK(Close(E.Read(1,2)->LengthCm,2.*std::sqrt(105.)));

    Wiring W;
    END_CHECK(E.Branches(E.Seen(),L,F,W) && W.Edges[0].A==2 && W.Edges[0].B==4);
    END_CHECK(L.Remove(Gear) && E.Branches(E.Seen(),L,F,W));
    END_CHECK(W.Count==6 && W.Pins==12 && W.Edges[0].A==0 && W.Edges[0].B==2);
    Wiring Extra;
    END_CHECK(Other.Panel.Branches(Other.Panel.Seen(),L,Other,Extra,W.Pins));
    END_CHECK(Extra.Pins==16 && Extra.Count==2 && Extra.Edges[0].A==12 && Extra.Edges[1].B==15);
    const auto Both=E.Seen();
    END_CHECK(!E.Branches(Start,L,F,W) && !E.Branches(Both,L,F,W,58));
    END_CHECK(!E.Branches(Both,L,F,W,2) && W.Pins==12);
    ++F.B.Revision;
    END_CHECK(!E.Set(Both,L,0,1,0,0,F) && !E.Branches(Both,L,F,W));
    --F.B.Revision;
    F.Blocked=true;
    END_CHECK(!E.Branches(Both,L,F,W));
    F.Blocked=false;
    auto Changed=L;
    auto Moved=L.Parts[1];
    Moved.Pos.Z+=4.;
    END_CHECK(Changed.Put(Moved) && !E.Branches(Both,Changed,F,W));
    END_CHECK(Changed.Remove(Bulb) && !E.Branches(Both,Changed,F,W));
    END_CHECK(E.Seen()==Both && W.Count==6 && W.Edges[1].B==3);

    // The two jumper bends per conductor have a 5 x 4 cm horizontal
    // half-span. Account for each routed end plus exactly one jacket.
    const double R1=OhmsPerM(Grade::Fine)*(1.+.02*(std::sqrt(50.)+std::sqrt(57.)));
    const double R2=OhmsPerM(Grade::Heavy)*(1.+.02*(std::sqrt(77.)+std::sqrt(105.)));
    const double I=PackDC::Volts/(PackDC::Ohms+LampOhm+R1+R2);
    PackDC Pack{100.};
    auto Supply=[&](bool Connected)
    {
        END_CHECK(E.Branches(E.Seen(),L,F,W));
        std::array<Branch,8> Circuit{{{0,1,PackDC::Ohms},{2,3,LampOhm}}};
        std::copy(W.Links().begin(),W.Links().end(),Circuit.begin()+2);
        NetworkDC N;
        NetworkDC::Sample S;
        NetworkDC::Sources Volts{PackDC::Volts};
        END_CHECK(N.Build(W.Pins,Circuit) && N.Solve(Volts,S));
        END_CHECK(!N.Probe(S,Circuit[4].A,0) && !N.Probe(S,Circuit[4].A,Circuit[5].A));
        END_CHECK(N.Probe(S,Circuit[4].A,Circuit[4].B).value_or(1.)==0.);
        StorageDC Store;
        END_CHECK(Store.Build(W.Pins,Circuit,0));
        const auto R=Store.Propose(Pack,.5,0.,0.);
        END_CHECK(R && !R->After.Tripped && Close(R->BalanceJ(),0.));
        if (Connected)
        {
            END_CHECK(Close(Circuit[2].Ohms,R1) && Close(Circuit[3].Ohms,R2));
            END_CHECK(Close(R->Amps[2],I) && Close(R->Amps[3],-I));
            END_CHECK(Close(R->Joules[1],I*I*LampOhm*.5) && Close(R->Joules[2]+R->Joules[3],I*I*(R1+R2)*.5));
            END_CHECK(Close(Pack.StoredJ-R->After.StoredJ,PackDC::Volts*I*.5));
        }
        else END_CHECK(R->After==Pack && !R->Joules[1] && !R->ResistiveJ);
        Pack=R->After;
    };
    Supply(true);
    END_CHECK(E.Set(Both,L,1,2,0,0,F) && E.Read(0,2)->PartId==Cell && !E.Read(1,2)->PartId);
    END_CHECK(!E.Set(Both,L,1,2,Bulb,1,F));
    Supply(false);
    END_CHECK(W.Edges[1].A==1 && W.Edges[1].B>=4);
    END_CHECK(E.Set(E.Seen(),L,1,2,Bulb,1,F));
    Supply(true);
    END_CHECK(E.Set(E.Seen(),L,0,1,0,0,F));
    Supply(false);
    END_CHECK(W.Edges[0].A>=4 && W.Edges[0].B==2 && !E.Branches(Both,L,F,W));
    END_CHECK(E.Set(E.Seen(),L,0,1,Cell,0,F));
    Supply(true);
    std::printf("Cable %.3f cm  lamp %.8f A  pair loss %.8f W  remaining %.8f J\n",
        E.LengthCm(),I,I*I*(R1+R2),Pack.StoredJ);
}

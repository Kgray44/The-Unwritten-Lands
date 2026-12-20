#include "CableCircuit.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Cable;
using namespace Ingenuity::Forge::Copper;
using Ingenuity::Flex::Point;
#define CUT_CHECK(X) do { if (!(X)) {std::fprintf(stderr,"CableCircuit %d: %s\n",__LINE__,#X);std::exit(1);} } while(false)
static bool Near(double A,double B) {return std::abs(A-B)<1.e-8;}

struct Field
{
    std::array<Surface,Path::Max+1> Mounts{};
    Ends Cable;
    double Shift=0.;
    Point WorldPoint(Vec P) const {return {1000.-P.Y+Shift,P.X-300.,P.Z+40.};}
    bool Current(const Support& S) const
    {
        return S.Id && S.Id<=Mounts.size() && Mounts[S.Id-1].Mount==S;
    }
    bool Current(const Surface& S) const {return Current(S.Mount) && Mounts[S.Mount.Id-1]==S;}
    bool Clear(Point A,Point B,double R) const {return std::min(A.Z,B.Z)>R;}
    double MeasureCm(const Support& Bank,int,const Part& P,int Pin) const
    {
        return (WorldPoint(P.Post(Pin))-Bank.At).Size();
    }
    bool Install(std::uint64_t Ticket,const Path& Cut)
    {
        return Cut.Ticket==Ticket && Cable.Lay(701,Cut,*this);
    }
    void Lay(Path::Material Material)
    {
        Draft D(Material,2400.);
        const auto R=D.Laid().RadiusCm();
        for (int I=0;I<=Path::Max;++I)
        {
            // Sixteen spans with alternating high and low mounting points.
            const Vec V{-46.+3.75*I,-40.+5.*I,140.+110.*(I%2)};
            const Point Normal{0.,1.,0.};
            auto& S=Mounts[I];
            S={{std::uint64_t(I+1),1,WorldPoint(V)-Normal*(R+.75)},Normal,false};
            if (!I) {CUT_CHECK(D.Begin(9,S,*this));continue;}
            Pivot SeatAt;
            CUT_CHECK(Seat(S,R,SeatAt));
            const double Span=(SeatAt.At-D.Laid().Pins[I-1].At).Size();
            CUT_CHECK(D.Place(9,S,150.-Span,*this));
        }
        const Path Paid=D.Laid();
        CUT_CHECK(D.Finish(9,*this) && Near(D.RemainingCm(),0.));
        CUT_CHECK(Cable.Routed() && *Cable.Routed()==Paid && Near(Cable.LengthCm(),2400.));
        CUT_CHECK(Cable.Bank(0)->At==Paid.Pins[0].At && Cable.Bank(1)->At==Paid.Pins[Path::Max].At);
        CUT_CHECK(Cable.Bank(0)->At!=Mounts[0].Mount.At);
        Ends Reject;
        auto TooLong=Paid;
        TooLong.LengthCm[0]+=.01;
        CUT_CHECK(TooLong.Valid() && !Reject.Lay(702,TooLong,*this) && !Reject.Count());
    }
};

static Circuit Drive(const Layout& L,const std::array<Wire,6>& Wires,int Count)
{
    std::array<Lead,6> Leads{};
    for (int I=0;I<Count;++I)
    {
        const auto& W=Wires[I];
        CUT_CHECK(!W.Id && W.CutCm>2400. && W.A==L.Parts[0].Id && W.B==L.Parts[1].Id);
        Leads[I]={2*L.Index(W.A)+W.From,2*L.Index(W.B)+W.To,.01*W.CutCm,W.Stock};
    }
    const std::array Devices{Device::Generator,Device::Lamp};
    auto Result=Solve(Devices,std::span<const Lead>(Leads.data(),Count),0);
    CUT_CHECK(Result.Valid && !Result.Trip);
    return Result;
}

int main()
{
    Layout L;
    Part Gen=Make(Kind::Generator),Lamp=Make(Kind::Lamp);
    Gen.Pos.Y=-40.; Lamp.Pos.Y=40.;
    CUT_CHECK(L.Put(Gen) && L.Put(Lamp));
    const auto G=L.Parts[0].Id,B=L.Parts[1].Id;
    Recipe Spec;
    CUT_CHECK(Spec.Set(0,{Colour::Red,Grade::Fine}) && Spec.Set(1,{Colour::Blue,Grade::Heavy}));
    CUT_CHECK(Spec.Add({Colour::Green,Grade::Standard}));
    Field H;
    H.Lay(Spec);
    auto& E=H.Cable;
    std::array<Wire,6> W{};
    int Count=-1;
    CUT_CHECK(E.Count()==3 && E.Stock()==Spec && Collect(E,L,H,W,Count) && !Count);
    CUT_CHECK(E.Set(E.Seen(),L,0,1,G,0,H) && E.Set(E.Seen(),L,1,2,B,1,H));
    CUT_CHECK(E.Read(0,1)->Post==H.WorldPoint(Gen.Post(0)));
    CUT_CHECK(Collect(E,L,H,W,Count) && !Count); // complementary loose ends on different cores
    CUT_CHECK(E.Set(E.Seen(),L,1,1,B,0,H) && Collect(E,L,H,W,Count) && Count==1);
    CUT_CHECK(!Drive(L,W,Count).Light);
    CUT_CHECK(E.Set(E.Seen(),L,0,2,G,1,H) && Collect(E,L,H,W,Count) && Count==2);
    const double Cm=2400.+2.*std::sqrt(164.);
    CUT_CHECK(Near(W[0].CutCm,Cm) && Near(W[1].CutCm,Cm));
    CUT_CHECK(W[0].Stock==Grade::Fine && W[1].Stock==Grade::Heavy);
    const auto Pair=Drive(L,W,Count);
    const double R=W[0].Resistance()+W[1].Resistance();
    const double A=EmfPerRadS/(ArmatureOhm+LampOhm+R);
    CUT_CHECK(Near(Pair.Amps,A) && Near(Pair.LeadAmps[0],A) && Near(Pair.LeadAmps[1],-A));
    CUT_CHECK(Near(Pair.Drag,Pair.Light+A*A*(R+ArmatureOhm)));
    Wiring Raw;
    CUT_CHECK(E.Branches(E.Seen(),L,H,Raw) && Near(Raw.Edges[0].Ohms,W[0].Resistance()));

    const auto Before=W;
    ++H.Mounts[7].Mount.Revision;
    CUT_CHECK(!Collect(E,L,H,W,Count) && W==Before && Count==2);
    --H.Mounts[7].Mount.Revision;
    H.Shift=1.;
    CUT_CHECK(!Collect(E,L,H,W,Count) && W==Before && Count==2);
    H.Shift=0.;
    CUT_CHECK(E.Set(E.Seen(),L,0,3,G,0,H) && E.Set(E.Seen(),L,1,3,B,0,H));
    CUT_CHECK(Collect(E,L,H,W,Count) && Count==3 && Drive(L,W,Count).Light>Pair.Light);
    CUT_CHECK(E.Set(E.Seen(),L,1,1,0,0,H) && Collect(E,L,H,W,Count) && Count==2);
    CUT_CHECK(W[0]==Before[1] && W[1].Stock==Grade::Standard && !W[2].A);

    Field Single;
    Single.Lay(Grade::Heavy);
    auto& One=Single.Cable;
    CUT_CHECK(One.Count()==1 && !One.Read(0,2) && One.Gauge(1)==Grade::Heavy);
    CUT_CHECK(One.Set(One.Seen(),L,0,1,G,1,Single) && One.Set(One.Seen(),L,1,1,B,1,Single));
    CUT_CHECK(Collect(One,L,Single,W,Count) && Count==1 && W[0].Stock==Grade::Heavy);
    CUT_CHECK(W[0].Uses(G,1) && W[0].Uses(B,1) && Near(W[0].CutCm,Cm));
    CUT_CHECK(One.Set(One.Seen(),L,0,1,0,0,Single) && Collect(One,L,Single,W,Count) && !Count && !W[0].A);
    std::printf("Measured run %.3f cm  conductor %.3f cm  lamp %.9f W at 1 rad/s\n",E.LengthCm(),Cm,Pair.Light);
}

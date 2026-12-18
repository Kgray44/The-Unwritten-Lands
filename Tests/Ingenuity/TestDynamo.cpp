#include "Composer.h"
#include "ForgeSwitch.h"
#include "ForgeRecord.h"
#include <cstdio>
#include <cstdlib>
using namespace Ingenuity::Forge;

#define EXPECT(X) do {if (!(X)) {std::fprintf(stderr,"Dynamo line %d: %s\n",__LINE__,#X); std::exit(1);}} while (false)

static void Place(Composer& C,Kind K,double Right=0.,double Up=0.)
{
    C.Pick(K);
    C.Translate({0.,Right,Up});
    EXPECT(C.Commit());
}
static void WireTo(Composer& C,int From,int To)
{
    const auto N=C.Built.Wires;
    C.Contact(From); C.RouteWheel(); C.Cycle(); C.Contact(To);
    EXPECT(C.Lead.A && C.CanLand && C.Built.Wires==N);
    EXPECT(C.Commit() && C.Built.Wires==N+1);
}
static void Run(Composer& C,int Frames)
{
    const auto Before=C.Power;
    for (int I=0;I<Frames;++I)
    {
        EXPECT(C.Power.Turning && C.Power.Advance(C.Built,C.Network,1./60.));
        EXPECT(std::abs(C.Power.Balance(C.Network))<1.e-8);
        EXPECT(C.Power.HeatJ>=Before.HeatJ && C.Power.LightJ>=Before.LightJ);
    }
}
int main()
{
    Composer C;
    Place(C,Kind::Bearing); Place(C,Kind::Shaft); Place(C,Kind::Crank);
    Place(C,Kind::Pulley);
    C.Pick(Kind::Pulley); C.Variant(1); C.Variant(1); C.Translate({0.,80.,0.});
    EXPECT(C.Commit());
    Place(C,Kind::Bearing); Place(C,Kind::Shaft); Place(C,Kind::Generator);
    C.Select(3); C.RouteWheel(); C.Cycle(); C.RouteWheel(); C.Tension(1); EXPECT(C.Commit());
    C.Tension(1); C.History(false);
    EXPECT(C.Active==7 && C.Built.Routes==1);
    Place(C,Kind::Switch,0.,70.); Place(C,Kind::Lamp,80.);
    C.Select(7);
    // Terminals cycle among electrical devices in stable ID order.
    WireTo(C,0,0); WireTo(C,1,0);
    C.Contact(1); C.RouteWheel(); C.Cycle();
    EXPECT(C.CanLand);
    C.Cancel();
    EXPECT(C.Built.Wires==2 && !C.Lead.A);
    C.Select(9); WireTo(C,1,1);
    EXPECT(C.Active==7 && C.Network.Plugged[7] && C.Network.Lamps[7]==0.);
    C.Cycle(); C.Turn(); Run(C,140);
    const auto Free=C.Power.Omega;
    EXPECT(Free>0. && C.Power.OutputW==0. && C.Network.Amps[7]==0.);
    const double Prior=C.Power.Kinetic(C.Network);
    {
        auto Hiccup=C;
        auto Smooth=C;
        Knife First,Second;
        First.Press(Hiccup); Second.Press(Smooth);
        EXPECT(First.Tick(Hiccup,.25));
        for (int N=0;N<30;++N) EXPECT(Second.Tick(Smooth,1./120.));
        EXPECT(Hiccup.Built.Parts[8].Closed && Hiccup.Power.LightJ>Smooth.Power.LightJ-1.e-10 &&
            Hiccup.Power.LightJ==Smooth.Power.LightJ && Hiccup.Power.Omega==Smooth.Power.Omega &&
            First.Blade.At==Second.Blade.At);
        EXPECT(Hiccup.Power.LightJ>C.Power.LightJ && Hiccup.Power.LightJ-C.Power.LightJ<1.);
    }
    Knife Handle;
    Handle.Press(C);
    EXPECT(Handle.Pending && !C.Built.Parts[8].Closed);
    Handle.Advance(C,1./20.);
    EXPECT(Handle.Blade.At>0. && Handle.Blade.At<.5 && !C.Built.Parts[8].Closed);
    Handle.Press(C);
    Handle.Advance(C,.7);
    EXPECT(!C.Built.Parts[8].Closed && !Handle.Pending);
    Handle.Press(C);
    C.Cycle();
    Handle.Advance(C,.7);
    EXPECT(!C.Built.Parts[8].Closed);
    C.Select(8);
    Handle.Press(C);
    for (int N=0;N<60;++N)
    {
        Handle.Advance(C,1./60.);
        if (N<9) EXPECT(!C.Built.Parts[8].Closed && C.Network.Generator==0.);
    }
    EXPECT(C.Built.Parts[8].Closed && C.Power.Turning && C.Power.Kinetic(C.Network)==Prior);
    Run(C,240);
    EXPECT(C.Power.OutputW>0. && C.Power.Omega<Free && C.Network.Generator==C.Network.Lamps[9]);
    double Metres=0.;
    for (int W=0;W<3;++W) Metres+=C.Built.LengthM(C.Built.Cables[W]);
    const double Ohm=.5+.02+12.+.02*Metres;
    const double Current=3.*.5/Ohm;
    EXPECT(std::abs(C.Network.Amps[7]-Current)<1.e-12);
    EXPECT(std::abs(C.Network.Lamps[9]-12.*Current*Current)<1.e-10);
    std::printf("DC 3 leads %.6f m %.6f ohm, crank %.6f -> %.6f rad/s, %.6f A, lamp %.6f W, residual %.12g J\n",
        Metres,Ohm,Free,C.Power.Omega,Current*C.Power.Omega,C.Power.OutputW,C.Power.Balance(C.Network));
    std::vector<std::uint8_t> Data,Again;
    EXPECT(Save(C.Built,C.Power,23,9,Data) && Data[5]==2 && Data.size()<65536);
    Layout Saved; Train Graph; Motion Spin;
    EXPECT(Load(Data,23,9,Saved,Spin,Graph) && Saved.Wires==3 && Saved.Parts[8].Closed);
    EXPECT(Save(Saved,Spin,23,9,Again) && Again==Data);
    {
        auto Brake=Spin;
        auto Coasting=Saved;
        Brake.Brake();
        EXPECT(Brake.Advance(Coasting,Graph,1./60.) && Brake.Turning &&
            Brake.Omega<Spin.Omega && Brake.Omega>0. && Brake.InputJ==Spin.InputJ);
        EXPECT(!Save(Coasting,Brake,23,9,Again));
        EXPECT(Brake.Advance(Coasting,Graph,.2) && Brake.Advance(Coasting,Graph,.2));
        EXPECT(!Brake.Turning && !Brake.Trip && !Brake.Braking && Brake.Omega==0. &&
            std::abs(Brake.Balance(Graph))<1.e-8 && Brake.LightJ>Spin.LightJ);
    }
    EXPECT(!Load(Data,22,9,Saved,Spin,Graph));
    auto Bad=Data; Bad.back()^=1;
    EXPECT(!Load(Bad,23,9,Saved,Spin,Graph));
    for (int I=0;I<120;++I)
    {
        Run(C,1);
        EXPECT(Spin.Advance(Saved,Graph,1./60.));
        EXPECT(Spin.LightJ==C.Power.LightJ && Spin.Omega==C.Power.Omega &&
               Spin.OutputW==C.Power.OutputW && C.Built.Parts[7].Spin==Saved.Parts[7].Spin);
    }
    C.ThrowSwitch(); Run(C,50);
    EXPECT(C.Power.OutputW==0. && C.Power.Omega>Spin.Omega);
    C.ThrowSwitch(); Run(C,30);
    C.Select(9); C.Contact(1); C.Tension(1);
    EXPECT(C.Built.Wires==2);
    C.Turn(); Run(C,30);
    EXPECT(C.Power.OutputW==0.);
    C.History(false);
    EXPECT(C.Built.Wires==3 && !C.Power.Turning);
    C.Select(7); C.Contact(0); C.RouteWheel(); C.Contact(1);
    EXPECT(C.Commit());
    C.Turn(); Run(C,15);
    EXPECT(C.Network.Tripped && C.Power.OutputW==0. && C.Network.Amps[7]==0.);
    C.Select(8); C.Remove();
    EXPECT(C.Built.Wires==2 && C.Built.Index(Saved.Parts[8].Id)<0);
    std::printf("PASS %zu bytes, 120 restored steps, cut, return, open and overload\n",Data.size());
}

#include "FieldRig.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define LOOM(X) do { if (!(X)) { std::fprintf(stderr,"Field loom %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

int main()
{
    auto Group=std::make_unique<Field::Rig>();
    auto& R=*Group;
    R.Open(73);
    auto& W=R.Bench;
    const auto& Seen=W.View.Seen;
    const auto& L=W.C.Built;
    const auto& N=W.C.Network;
    const auto& M=W.C.Power;
    auto Mount=[&](Kind K,Vec P)
    {
        LOOM(R.Mount(Seen,K,P).Status==Result::Committed);
        return R.Installed[R.Count-1].Item;
    };
    const Id Crank=Mount(Kind::Crank,{0.,-90.,0.});
    const Id Gen=Mount(Kind::Generator,{0.,-10.,0.});
    const Id Switch=Mount(Kind::Switch,{15.,58.,0.});
    const Id Lamp=Mount(Kind::Lamp,{-20.,128.,0.});
    LOOM(R.Link(Seen,{0,Gen,Switch,0,0}).Status==Result::Committed);
    const auto Direct=L.Cables[0];
    const auto Before=Seen;
    constexpr Id Base=Train::CoreBase;
    std::array<Wire,2> Run{{{Base+1,Switch,Lamp,1,0,182.,Copper::Grade::Fine},
        {Base+6,Lamp,Gen,1,1,215.,Copper::Grade::Heavy}}};
    LOOM(R.PatchCores(Seen,Run).Status==Result::Committed);
    LOOM(Seen.Revision==Before.Revision+1 && N.Valid && !N.Generator && !N.Tripped);
    const auto Installed=Seen;
    auto Unchanged=[&]()
    {
        LOOM(Seen==Installed && L.Wires==1 && L.Cables[0]==Direct);
        LOOM(W.C.Cores().size()==2 && W.C.Cores()[0]==Run[0] && W.C.Cores()[1]==Run[1]);
    };
    LOOM(R.PatchCores(Before,{}).Status!=Result::Committed);
    LOOM(R.Link(Seen,{0,Lamp,Switch,0,1}).Status!=Result::Committed);
    Unchanged();
    auto Refused=[&](Wire Bad)
    {
        const std::array<Wire,2> Wrong{Bad,Run[1]};
        LOOM(R.PatchCores(Seen,Wrong).Status!=Result::Committed);
        Unchanged();
    };
    Refused({Base+1,Switch,Gen,0,0,200.}); // same pair as the straight lead
    Refused({Base+1,Gen,Lamp,1,1,200.});   // same pair as core six
    Refused({Base+6,Switch,Lamp,1,0,200.});
    Refused({Base+Train::MaxCores+1,Switch,Lamp,1,0,200.});
    Refused({Base+1,Switch,Lamp,2,0,200.});
    Refused({Base+1,Crank,Lamp,0,0,200.});
    Refused({Base+1,Switch,999,0,0,200.});
    Refused({Base+1,Switch,Lamp,1,0,1.});
    Refused({Base+1,Switch,Lamp,1,0,std::numeric_limits<double>::quiet_NaN()});
    Refused({Base+1,Switch,Lamp,1,0,200.,static_cast<Copper::Grade>(99)});
    std::array<Wire,7> Excess{};
    LOOM(R.PatchCores(Seen,Excess).Status!=Result::Committed);
    Unchanged();
    auto Extra=L;
    Extra.Wires=MaxWires-1;
    LOOM(!Train::ValidCores(Extra,Run));
    for (const auto KindToAdd:{Kind::Motor,Kind::Battery})
    {
        Extra=L;
        auto P=Make(KindToAdd);
        P.Pos.Y=195.;
        LOOM(Extra.Put(P) && !Train::ValidCores(Extra,Run));
    }

    auto Act=[&](Id Item)
    {
        LOOM(R.Use(Seen,Item).Status==Result::Committed);
        for (int I=0;I<180;++I) W.Advance(R.Access,1./120.);
    };
    Act(Switch);
    const int Bulb=L.Index(Lamp),Source=L.Index(Gen);
    LOOM(!W.Blade.Pending && N.Generator>0. && N.Metered[0] && N.Metered[1] && N.Metered[2]);
    const double Ohms=Copper::ArmatureOhm+Copper::SwitchOhm+Copper::LampOhm+
        Direct.Resistance()+Run[0].Resistance()+Run[1].Resistance();
    const double Amps=Copper::EmfPerRadS*std::abs(N.Ratios[Source])/Ohms;
    LOOM(std::abs(N.LeadAmps[0]-Amps)<1.e-9 && std::abs(N.LeadAmps[2]-Amps)<1.e-9);
    LOOM(std::abs(N.Lamps[Bulb]-Amps*Amps*Copper::LampOhm)<1.e-9);
    Act(Crank);
    LOOM(M.Turning && !M.Trip && M.LightWatts(N,Bulb)>0. && M.LightJ>0.);
    LOOM(R.PatchCores(Seen,{}).Status!=Result::Committed && W.C.Cores().size()==2);
    Act(Crank);
    LOOM(!M.Turning && std::abs(M.Balance(N))<1.e-7);
    const double Input=M.InputJ,Light=M.LightJ;
    Run[0].CutCm+=80.;
    LOOM(R.PatchCores(Seen,Run).Status==Result::Committed && N.LeadAmps[1]<Amps);
    LOOM(R.PatchCores(Seen,{}).Status==Result::Committed);
    LOOM(W.C.Cores().empty() && L.Wires==1 && L.Cables[0]==Direct && !N.Generator &&
        !N.Metered[1] && !N.Lamps[Bulb] && M.InputJ==Input && M.LightJ==Light);
    LOOM(R.Link(Seen,{0,Switch,Lamp,1,0}).Status==Result::Committed && L.Wires==2);
    std::puts("Field loom: mixed series circuit, resistance, switch and isolation PASS");
}

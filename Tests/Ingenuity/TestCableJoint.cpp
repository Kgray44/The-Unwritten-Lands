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
    const Id Second=Mount(Kind::Lamp,{-20.,205.,0.});
    constexpr Id B=Train::CoreBase,J=JointBase+1,K=JointBase+2;
    // Two 3-way crimps on separate cores. Generator feeds both lamps.
    std::array<Wire,6> Span{{
        {B+1,Gen,J,0,0,150.}, {B+2,J,Lamp,0,0,180.}, {B+3,J,Second,0,0,190.},
        {B+4,Gen,K,1,0,150.}, {B+5,K,Lamp,0,1,180.}, {B+6,K,Second,0,1,190.}}};
    (void)Switch;
    const auto Old=Seen;
    LOOM(R.PatchCores(Seen,Span).Status==Result::Committed);
    LOOM(R.PatchCores(Old,{}).Status!=Result::Committed);
    auto Bad=Span;
    Bad[0].To=1;
    LOOM(R.PatchCores(Seen,Bad).Status!=Result::Committed);
    Bad=Span;
    Bad[0].B=JointBase+JointSlots+1;
    LOOM(R.PatchCores(Seen,Bad).Status!=Result::Committed);
    const int A=L.Index(Lamp),Z=L.Index(Second);
    LOOM(N.Valid && !N.Tripped && N.Lamps[A]>0. && N.Lamps[Z]>0.);
    LOOM(std::abs(N.LeadAmps[0]-N.LeadAmps[1]-N.LeadAmps[2])<1.e-8);
    LOOM(std::abs(N.LeadAmps[3]+N.LeadAmps[0])<1.e-8);
    const double Arm1=Copper::LampOhm+Span[1].Resistance()+Span[4].Resistance();
    const double Arm2=Copper::LampOhm+Span[2].Resistance()+Span[5].Resistance();
    const double Ohms=Copper::ArmatureOhm+Span[0].Resistance()+Span[3].Resistance()+1./(1./Arm1+1./Arm2);
    LOOM(std::abs(Copper::EmfPerRadS*std::abs(N.Ratios[L.Index(Gen)])/Ohms-N.LeadAmps[0])<1.e-8);
    auto Turn=[&](){
        LOOM(R.Use(Seen,Crank).Status==Result::Committed);
        for (int I=0;I<180;++I) W.Advance(R.Access,1./120.);
    };
    Turn();
    LOOM(M.Turning && !M.Trip && M.LightWatts(N,A)>0. && M.LightWatts(N,Z)>0.);
    LOOM(R.PatchCores(Seen,{}).Status!=Result::Committed);
    Turn();
    LOOM(!M.Turning);
    LOOM(R.PatchCores(Seen,{Span.data(),5}).Status==Result::Committed);
    LOOM(N.Valid && !N.Tripped && N.Lamps[A]>0. && N.Lamps[Z]<1.e-12);
    LOOM(R.PatchCores(Seen,{Span.data(),4}).Status==Result::Committed);
    LOOM(N.Valid && N.Lamps[A]<1.e-12 && N.Lamps[Z]<1.e-12);
    std::puts("PASS two separate three-way crimps, current, loss, open circuit and branch removal");
}

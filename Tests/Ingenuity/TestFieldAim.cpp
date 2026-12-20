#include "FieldAim.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge;
namespace S=Ingenuity::Forge::Spatial;
#define CHECKED(X) do { if (!(X)) {std::fprintf(stderr,"Field aim line %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)

int main()
{
    Layout L;
    auto& Lamp=L.Parts[0];
    Lamp=Make(Kind::Lamp);
    Lamp.Id=1;
    Lamp.Pos={-20.,128.,102.};
    Lamp.Pedestal=true;
    L.Count=1;
    auto& Switch=L.Parts[1];
    Switch=Make(Kind::Switch);
    Switch.Pos={15.,58.,102.};
    Switch.Pedestal=true;
    Switch.Id=2;
    ++L.Count;

    // Oblique level-site witness. The original centre aim selects L0.
    const Vec Centre=Lamp.Pos-Lamp.Axis()*4.;
    const Vec Start{-155.,-90.,160.};
    CHECKED(S::Nearest(L,Start,Centre-Start).Pin==0);
    for (const Vec P:{Start,Vec{-300.,-315.,220.},Vec{-220.,-150.,190.}})
    {
        const auto Body=S::Nearest(L,P,Centre+Lamp.Up()*6.-P);
        CHECKED(Body.Item==Lamp.Id && Body.Pin<0);
        const auto Lever=S::Nearest(L,P,Switch.Pos-Switch.Axis()*7.03+Switch.Up()*6.-P);
        CHECKED(Lever.Item==Switch.Id && Lever.Pin<0);
        for (int Pin=0;Pin<2;++Pin)
        {
            const auto Terminal=S::Nearest(L,P,Lamp.Post(Pin)-P);
            CHECKED(Terminal.Item==Lamp.Id && Terminal.Pin==Pin);
        }
    }

    // Synthetic live jacket centrelines pass in front of the real lamp
    // housing. No layout or electrical mutation is required to aim.
    const Vec Eye{-175.,128.,102.},Unit{1.,0.,0.};
    const auto Housing=S::Nearest(L,Eye,Unit);
    CHECKED(Housing.Item==Lamp.Id && Housing.Pin<0 && Housing.Distance==148.);
    L.Wires=2;
    L.Cables[0].Id=19;
    L.Cables[1].Id=31;
    std::array<Vec,2> Centres{Vec{-80.,128.,102.},Vec{-125.,128.,102.3}};
    int Reads=0,Checks=0;
    unsigned Mask=3;
    double BlockedX=0.;
    auto Aim=[&](S::Pick Hit)
    {
        Reads=Checks=0;
        return Field::FrontLead(L,Hit,Eye,Unit,[&](int Slot,S::Polyline& Out)
        {
            ++Reads;
            if (!(Mask&(1u<<Slot))) return false;
            for (int I=0;I<int(Out.size());++I) Out[I]=Centres[Slot]+Vec{0.,I-5.,0.};
            return true;
        },[&](Vec P){++Checks;return P.X!=BlockedX;});
    };
    const auto Front=Aim(Housing);
    CHECKED(Front.Item==31 && Front.PointCm.X==-125.);
    CHECKED(Aim({}).Item==31);
    BlockedX=-125.;
    CHECKED(Aim(Housing).Item==19);
    BlockedX=0.;
    Mask=1;
    CHECKED(Aim(Housing).Item==19);
    Mask=0;
    CHECKED(!Aim(Housing).Item && Checks==0);
    Mask=3;
    const auto Terminal=S::Nearest(L,Eye,Lamp.Post(1)-Eye);
    CHECKED(Terminal.Pin==1 && !Aim(Terminal).Item && Reads==0);
    Centres[0].X=Centres[1].X=-27.;
    CHECKED(!Aim(Housing).Item && Checks==0);
    Centres[0].X=Centres[1].X=-24.;
    CHECKED(!Aim(Housing).Item && Checks==0);
    Centres[0]=Centres[1]={-80.,128.,102.5};
    CHECKED(!Aim(Housing).Item && Checks==0);
    CHECKED(Aim({}).Item==19);
    std::swap(L.Cables[0],L.Cables[1]);
    CHECKED(Aim({}).Item==19);
    Centres[0].Z=Centres[1].Z=105.;
    CHECKED(!Aim({}).Item && Checks==0);
    std::puts("Field aim: oblique housings, explicit terminals, crossing, visibility, occlusion, soft aim and stable ID passed");
}

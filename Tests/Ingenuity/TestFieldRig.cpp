#include "FieldRig.h"
#include "FieldCable.h"
#include "WorkshopContinuity.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

#define CHECKED(X) do { if (!(X)) {std::fprintf(stderr,"Field rig line %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)

static void Accepted(Reply R)
{
    if (R.Status!=Result::Committed) std::fprintf(stderr,"Rejected: %s\n",R.Detail);
    CHECKED(R.Status==Result::Committed);
}

int main()
{
    {
        auto Remote=std::make_unique<Field::Rig>();
        Remote->Open(103);
        auto& W=Remote->Bench;
        const auto& Seen=W.View.Seen;
        Accepted(Remote->Mount(Seen,Kind::Switch,{33.,0.,0.}));
        Accepted(Remote->Mount(Seen,Kind::Lamp,{10200.,-20500.,-1900.}));
        Accepted(Remote->Mount(Seen,Kind::Crank,{-9100.,1000.,870.}));
        CHECKED(Remote->Mount(Seen,Kind::Generator,{-9090.,1080.,870.}).Status!=Result::Committed);
        Accepted(Remote->Mount(Seen,Kind::Generator,{-9100.,1080.,870.}));
        CHECKED(W.C.Network.Valid && W.C.Network.Tracks[0].Engaged);
        const auto& L=W.C.Built;
        auto PartOnGround=L.Parts[0];
        CHECKED(PartOnGround.OnStand && PartOnGround.Fits());
        CHECKED(W.Preview(Remote->Access,Seen,Placement{PartOnGround}).State.Status==Result::Rejected);
        PartOnGround=L.Parts[1];
        PartOnGround.OnStand=false;
        CHECKED(!PartOnGround.Fits());
        CHECKED(Remote->Mount(Seen,Kind::Lamp,{10200.,-20500.,-1900.}).Status!=Result::Committed);
        CHECKED(Remote->Mount(Seen,Kind::Lamp,{400001.,0.,0.}).Status!=Result::Committed);
    }
    auto Host=std::make_unique<Field::Rig>();
    auto& R=*Host;
    R.Open(101);
    auto& W=R.Bench;
    const auto& Seen=W.View.Seen;
    const auto& L=W.C.Built;
    auto Find=[&](Kind K)
    {
        Id Found=0;
        for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==K)
        {
            CHECKED(!Found);
            Found=L.Parts[I].Id;
        }
        CHECKED(Found);
        return Found;
    };
    auto Advance=[&](int Steps)
    {
        for (int I=0;I<Steps;++I) W.Advance(R.Access,1./120.);
    };
    const auto Empty=Seen;
    auto Spoof=Make(Kind::Switch);
    Spoof.Pedestal=true;
    CHECKED(W.Preview(R.Access,Seen,Placement{Spoof}).State.Status==Result::Rejected);
    CHECKED(!W.Previewed.Key.Sequence && L.Count==0 && Seen==Empty);
    W.ClearDraft();
    CHECKED(R.Mount(Seen,Kind::Bearing,{0.,0.,0.}).Status!=Result::Committed);
    Accepted(R.Mount(Seen,Kind::Crank,{0.,-90.,0.}));
    const Id Crank=Find(Kind::Crank);
    const auto First=Seen;
    const auto Next=L.Next;
    CHECKED(R.Mount(Empty,Kind::Generator,{0.,-10.,0.}).Status!=Result::Committed);
    CHECKED(R.Mount(Seen,Kind::Lamp,{0.,-90.,0.}).Status!=Result::Committed);
    CHECKED(Seen==First && L.Next==Next && L.Routes==0);
    Accepted(R.Mount(Seen,Kind::Generator,{0.,-10.,0.}));
    const Id Generator=Find(Kind::Generator);
    CHECKED(L.Routes==1 && W.C.Network.Valid && W.C.Network.Tracks[0].Engaged);
    const auto Belt=L.Paths[0];
    CHECKED(R.Mount(Seen,Kind::Crank,{0.,-175.,0.},0.,Crank).Status!=Result::Committed);
    CHECKED(R.Mount(Seen,Kind::Generator,{4.,-10.,0.},0.,Generator).Status!=Result::Committed);
    CHECKED(L.Paths[0].Id==Belt.Id && L.Paths[0].Rest==Belt.Rest && L.Routes==1);
    CHECKED(std::abs(W.C.Network.Ratios[L.Index(Generator)]-.5)<1.e-10);
    Accepted(R.Mount(Seen,Kind::Switch,{15.,58.,0.}));
    const Id Switch=Find(Kind::Switch);
    Accepted(R.Mount(Seen,Kind::Lamp,{-20.,128.,0.}));
    const Id Lamp=Find(Kind::Lamp);
    CHECKED(R.Count==4 && L.Wires==0 && W.View.Inspect(Lamp).Shape.Pedestal);

    Accepted(R.Link(Seen,{0,Generator,Switch,0,0}));
    Accepted(R.Link(Seen,{0,Switch,Lamp,1,0}));
    Accepted(R.Link(Seen,{0,Lamp,Generator,1,1}));
    CHECKED(L.Wires==3 && W.C.Network.Generator==0.);
    const auto Original=L.Cables;
    const Id Feed=Original[1].Id;
    CHECKED(Feed && Original[1].Uses(Switch,1) && Original[1].Uses(Lamp,0));
    CHECKED(R.Link(Seen,{0,Lamp,Switch,0,1}).Status!=Result::Committed);

    Accepted(R.Use(Seen,Switch));
    Advance(120);
    CHECKED(!W.Blade.Pending && W.View.Inspect(Switch).Shape.Closed);
    Accepted(R.Use(Seen,Crank));
    Advance(360);
    const auto Watts=W.View.Inspect(Lamp).Measures.LampW;
    CHECKED(Watts && *Watts>0. && W.C.Power.LightJ>0. && W.C.Power.Omega>0.);
    CHECKED(W.View.Inspect(Generator).Measures.GeneratorA.value_or(0.)>0.);
    CHECKED(R.Adjust(Seen,Feed,1).Status!=Result::Committed && L.Cables==Original);
    auto Stop=[&]()
    {
        Accepted(R.Use(Seen,Crank));
        CHECKED(W.C.Power.Braking);
        Advance(240);
        CHECKED(!W.C.Power.Turning && !W.C.Power.Braking && W.C.Power.Omega==0.);
        CHECKED(!W.C.Power.Trip && std::abs(W.C.Power.Balance(W.C.Network))<1.e-7);
    };
    Stop();

    const auto BeforeAdjust=Seen;
    auto WrongBinding=Seen;
    ++WrongBinding.Binding;
    CHECKED(R.Adjust(WrongBinding,Feed,1).Status!=Result::Committed);
    CHECKED(R.Adjust(Seen,Feed,0).Status!=Result::Committed && L.Cables==Original);
    Accepted(R.Adjust(Seen,Feed,1));
    auto Longer=Original;
    Longer[1].CutCm+=5.;
    CHECKED(L.Cables==Longer);
    CHECKED(R.Cut(BeforeAdjust,Feed).Status!=Result::Committed && L.Cables==Longer);
    const auto BeforeMove=L.Next;
    Accepted(R.Mount(Seen,Kind::Lamp,{-20.,123.,0.},0.,Lamp));
    const auto Moved=W.View.Inspect(Lamp).Shape;
    CHECKED(Moved.Id==Lamp && Moved.Pos.Y==123. && L.Next==BeforeMove);
    CHECKED(R.Count==4 && R.Find(Lamp)>=0 && R.Installed[R.Find(Lamp)].Sole.Y==123.);
    CHECKED(L.Wires==3 && L.Cables==Longer && W.C.Network.Generator>0.);
    for (int I=0;I<L.Wires;++I)
    {
        const auto& WireNow=L.Cables[I];
        CHECKED(L.WireClear(WireNow) && std::abs(100.*L.LengthM(WireNow)-WireNow.CutCm)<1.e-6);
    }
    const auto BeforeFar=Seen;
    CHECKED(R.Mount(Seen,Kind::Lamp,{-20.,170.,0.},0.,Lamp).Status!=Result::Committed);
    CHECKED(Seen==BeforeFar && L.Cables==Longer && L.Next==BeforeMove && R.Count==4);
    CHECKED((W.View.Inspect(Lamp).Shape.Pos-Moved.Pos).Norm()==0.);

    // The return lead is moving when the middle wire is disconnected.
    // Exercise the real compaction, permutation and span with a portable
    // stand-in for the renderer resource, including its field contact slot.
    struct Cord
    {
        std::uint32_t Id=0;
        Wire Installed{};
        std::uint8_t FieldSlot=0;
        Jacket::FieldCable::BodyType Body;
    };
    struct Rack
    {
        Cord Cords[MaxWires];
        Jacket::FieldCable Lines[MaxWires];
    };
    auto Bank=std::make_unique<Rack>();
    auto& Cords=Bank->Cords;
    for (int I=0;I<MaxWires;++I)
    {
        Cords[I].FieldSlot=std::uint8_t(I);
        if (I>=L.Wires) continue;
        Cords[I].Id=L.Cables[I].Id;
        Cords[I].Installed=L.Cables[I];
    }
    const Jacket::Sleeves Ends(L);
    CHECKED(Ends.Valid[2]);
    const auto& Shape=Ends.Paths[2];
    const auto A=Jacket::At(Shape.P[2]),B=Jacket::At(Shape.P[3]);
    auto& Return=Cords[2].Body;
    Jacket::FieldCable::Configure(Return);
    CHECKED(Return.Advance(0.,A,B,Shape.FreeCm));
    Return.Kick({-30.,0.,0.});
    Return.Advance(1./60.,A,B,Shape.FreeCm);
    auto Control=Return;
    auto& Touched=Bank->Lines[2];
    Touched.SetSleeves(Shape);
    Touched.Fresh=false;
    Touched.OnPlayer=true;
    Touched.OnScene=true;
    Jacket::BenchContinuity History;
    CHECKED(History.Bind(R.Access.Installation));
    const auto Shown=W.C.GeometryRevision;
    Accepted(R.Cut(Seen,Feed));
    CHECKED(L.Wires==2 && L.Cables[0]==Original[0] && L.Cables[1]==Original[2]);
    const Jacket::Sleeves After(L);
    Id Removed=0;
    History.Prepare(Cords,L,true,Shown,W.C.GeometryRevision,History.Bind(R.Access.Installation),
        [&](const Cord&,int I){return After.Valid[I];},[&](Id Item){Removed=Item;});
    CHECKED(Removed==Feed && History.Items[1].Retained && History.Items[1].From==2);
    CHECKED(Cords[1].Id==Original[2].Id && Cords[1].Body.Nodes==Control.Nodes);
    const auto& Kept=Bank->Lines[Cords[1].FieldSlot];
    CHECKED(&Kept==&Touched && Kept.OnPlayer && Kept.OnScene && !Kept.Fresh);
    CHECKED(Cords[2].FieldSlot==1 && Bank->Lines[Cords[2].FieldSlot].Fresh);
    Cords[1].Body.Advance(1./60.,A,B,Shape.FreeCm);
    Control.Advance(1./60.,A,B,Shape.FreeCm);
    CHECKED(Cords[1].Body.Nodes==Control.Nodes);
    CHECKED(R.Cut(Seen,Feed).Status!=Result::Committed);
    Accepted(R.Use(Seen,Crank));
    Advance(240);
    const auto Dark=W.View.Inspect(Lamp).Measures.LampW;
    CHECKED(W.C.Power.Omega>0. && Dark && *Dark==0.);
    Stop();
    std::printf("PASS four mounts, belt, stale and clearance guards, %.3f W, brake, 5 cm adjustment, move, reach and cut\n",*Watts);
}

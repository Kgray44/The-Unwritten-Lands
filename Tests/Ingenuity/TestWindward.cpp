#include "WorkshopDrive.h"
#include "LooseLine.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

#define CHECKED(X) do { if (!(X)) {std::fprintf(stderr,"Workshop line %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

struct ClearWorld
{
    bool Nearby() const {return false;}
    bool Project(Ingenuity::Flex::Point,Ingenuity::Flex::Point,Ingenuity::Flex::Point,
        Ingenuity::Flex::Point,double,double&,Ingenuity::Flex::Point&,double&) {std::abort();}
};
int main()
{
    auto H=std::make_unique<Workbench>();
    auto& W=*H;
    const Grant G{102,11,Access::Edit};
    W.Refresh(G);
    auto Do=[&](Operation Action,Id Item=0)
    {
        const auto R=W.Act(G,W.View.Seen,Action,Item);
        if (R.Status!=Result::Committed) std::fprintf(stderr,"rejected %s\n",R.Detail);
        CHECKED(R.Status==Result::Committed);
    };
    auto Install=[&](Request Q)
    {
        const auto V=W.Preview(G,W.View.Seen,Q);
        if (V.State.Status!=Result::Preview) std::fprintf(stderr,"preview %s\n",V.State.Detail);
        CHECKED(V.State.Status==Result::Preview);
        CHECKED(W.Submit(G,V.Key).Status==Result::Committed);
        CHECKED(W.Submit(G,V.Key).Status==Result::Rejected);
        return V.Item;
    };
    const auto Old=W.View.Seen;
    Do(Operation::Starter);
    CHECKED(W.View.Installed.Count==9 && W.View.Installed.Routes==1);
    CHECKED(W.Act(G,Old,Operation::Undo).Why==Reason::Stale);
    const auto& Pulley=W.C.Built.Parts[3];
    const Vec Camera{-590.,0.,163.};
    CHECKED(Nearest(W.C.Built,Camera,Pulley.Pos+Pulley.Up()*11.-Camera).Item==Pulley.Id);
    const auto Last=W.View.Installed.Next;
    Do(Operation::Undo);
    CHECKED(!W.View.Installed.Count && W.View.Installed.Next==Last);
    Do(Operation::Starter);
    CHECKED(W.Act(G,W.View.Seen,Operation::Starter).Status==Result::Rejected);
    const auto Generator=W.View.Installed.Parts[7].Id;
    auto Toggle=Make(Kind::Switch); Toggle.Pos={33.,55.,205.};
    auto Bulb=Make(Kind::Lamp); Bulb.Pos={33.,125.,145.};
    const auto S=Install(Placement{Toggle}),L=Install(Placement{Bulb});
    for (const auto Item:{Generator,S,L})
    {
        const auto P=W.View.Inspect(Item).Shape;
        for (int I=0;I<2;++I)
        {
            Vec Eye{-630.,0.,139.};
            const auto Picked=Nearest(W.C.Built,Eye,P.Post(I)-Eye);
            CHECKED(Picked.Item==Item && Picked.Pin==I);
        }
    }
    Install(Wire{0,Generator,S,0,0});
    Install(Wire{0,S,L,1,0});
    const auto LastWire=Install(Wire{0,L,Generator,1,1});
    const auto Wired=W.View.Installed;
    Do(Operation::Remove,S);
    CHECKED(W.View.Installed.Index(S)<0 && W.View.Installed.Wires==1);
    CHECKED(W.View.Installed.Cables[0].Id==LastWire && W.View.Installed.Routes==1);
    Do(Operation::Undo);
    CHECKED(W.View.Installed.Index(S)>=0 && W.View.Installed.Wires==3 && W.View.Installed.Cables==Wired.Cables);
    // Add two parallel lamps. The switch and generator return each
    // accept three branches, in both source and destination order.
    for (double Z : {75.,220.})
    {
        Bulb.Pos.Z=Z;
        const auto Other=Install(Placement{Bulb});
        Install(Wire{0,Other,S,0,1});
        Install(Wire{0,Generator,Other,1,1});
        CHECKED(CheckPosts(W.View.Installed,{0,S,Other,1,0}).Why==Reason::Duplicate);
    }
    const auto Post=W.View.Inspect(S).Sockets.Items[1];
    CHECKED(Post.Attached==3 && Post.Accessible);
    CHECKED(CheckPosts(W.View.Installed,{0,S,S,1,1}).Why==Reason::SamePost);
    const auto Branches=W.View.Installed;
    const auto BeforeDelete=W.View.Seen;
    CHECKED(W.Can({102,11,Access::Inspect},BeforeDelete,Operation::Remove,S).Why==Reason::ReadOnly);
    Do(Operation::Remove,S);
    CHECKED(W.View.Installed.Wires==3 && W.View.Installed.Index(S)<0);
    CHECKED(W.Act(G,BeforeDelete,Operation::Remove,L).Why==Reason::Stale);
    for (int I=0;I<3;++I) CHECKED(W.View.Installed.Cables[I]==Branches.Cables[2+2*I]);
    Do(Operation::Undo);
    CHECKED(W.View.Installed.Cables==Branches.Cables && W.View.Installed.Wires==7);
    for (int I=0;I<6;++I) Do(Operation::Undo);
    CHECKED(W.View.Installed.Cables==Wired.Cables);
    WireDetail::Lead Curve;
    CHECKED(Curve.Set(W.View.Inspect(S).Shape,W.View.Inspect(L).Shape,Wired.Cables[1]));
    double Measured=0.;
    for (int I=1;I<Curve.Tip;++I)
    {
        CHECKED(Curve.Path[I].X>=20.39 && Curve.Path[I].X<=24.01);
        Measured+=(Curve.Path[I+1]-Curve.Path[I]).Norm();
    }
    CHECKED(std::abs(Measured-100.*Wired.LengthM(Wired.Cables[1]))<1.e-6);
    CHECKED(Curve.Path[Curve.First+6].Z<.5*(Curve.P[2].Z+Curve.P[3].Z)-1.);
    std::printf("PASS three branches, cascade, undo and %.2f cm curved switch lead\n",Measured);
    Do(Operation::Remove,LastWire);
    CHECKED(W.View.Installed.Wires==2);
    Do(Operation::Undo);
    CHECKED(W.View.Installed.Wires==3);
    Do(Operation::Crank);
    CHECKED(W.C.Power.Omega==0.);
    CHECKED(W.Can(G,W.View.Seen,Operation::Remove,S).Why==Reason::Moving);
    for (int I=0;I<120;++I) W.Advance(G,1./60.);
    CHECKED(*W.View.Inspect(L).Measures.LampW==0.);
    Do(Operation::Switch,S);
    W.Advance(G,1./60.);
    CHECKED(W.Blade.Pending && *W.View.Inspect(L).Measures.LampW==0.);
    for (int I=0;I<180;++I) W.Advance(G,1./60.);
    const auto Power=*W.View.Inspect(L).Measures.LampW;
    CHECKED(Power>1. && W.C.Power.LightJ>0. && std::abs(W.C.Power.Balance(W.C.Network))<1.e-8);
    const auto Phase=W.View.Seen;
    const auto Paid=W.C.Power.InputJ;
    const auto Before=W.C.Power.Kinetic(W.C.Network);
    W.Release();
    double CrossingW=0.;
    // Leaving the workbench preserves the running state. Walking along
    // the front of the stand displaces each material, then releases it.
    Ingenuity::Flex::HangingSet Lines;
    ClearWorld Scene;
    int Mask=0,Pair=0;
    double Peak=0.;
    for(int I=0;I<1100;++I)
    {
        const double Y=std::min(160.,-128.+I*7.);
        Lines.Advance(1./60.,{{-180.,Y,22.},{-180.,Y,130.},35.},{},Scene);
        Mask|=Lines.BodyMask;Pair|=Lines.PairMask;
        Peak=std::max(Peak,std::abs(Lines.Line[0].Nodes.back().Y));
        W.Advance({},1./60.);
        if (I==29) CrossingW=W.C.Power.OutputW;
    }
    CHECKED(Mask==7 && Peak>10. && Lines.Sleeping && std::abs(Lines.Line[0].Nodes.back().Y)<.3);
    CHECKED(W.Act(G,Phase,Operation::Switch,S).Why==Reason::Stale);
    std::printf("At crossing %.3f W, kinetic %.4f -> %.4f J, external work %.6f J\n",CrossingW,Before,W.C.Power.Kinetic(W.C.Network),W.C.Power.InputJ-Paid);
    CHECKED(CrossingW>0. && W.C.Power.InputJ==Paid && W.C.Power.Kinetic(W.C.Network)<Before);
    CHECKED(std::abs(W.C.Power.Balance(W.C.Network))<1.e-7 && !W.C.Power.Trip);
    W.Refresh(G);
    if (W.C.Power.Turning)
    {
        Do(Operation::Crank);
        for (int I=0;I<180;++I) W.Advance(G,1./60.);
    }
    Do(Operation::Crank);
    for (int I=0;I<180;++I) W.Advance(G,1./60.);
    CHECKED(*W.View.Inspect(L).Measures.LampW>1.);
    Do(Operation::Switch,S);
    for (int I=0;I<60;++I) W.Advance(G,1./60.);
    CHECKED(*W.View.Inspect(L).Measures.LampW==0.);
    Do(Operation::Crank);
    CHECKED(W.C.Power.Braking && W.C.Power.Omega>0.);
    for(int I=0;I<120;++I) W.Advance(G,1./60.);
    CHECKED(!W.C.Power.Turning && !W.C.Power.Omega && !W.C.Power.Braking);
    std::printf("PASS starter undo, 6 posts, three leads, knife delayed, %.4f W, return dark, coast to rest. Body %d pair %d cable peak %.2f cm. Balance %.10f J\n",Power,Mask,Pair,Peak,W.C.Power.Balance(W.C.Network));
}

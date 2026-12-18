// Portable C++20 placement and topology checks. Electrical solving is
// separate. Here only explicit terminal connections create a junction.
#include "Forge.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::Forge;

void Need(bool OK,const char* Label)
{
    if (!OK)
    {
        std::fprintf(stderr,"FAIL %s\n",Label);
        std::exit(1);
    }
}

Part At(Kind Type,double Y,double Z)
{
    auto P=Make(Type);
    P.Pos.Y=Y;
    P.Pos.Z=Z;
    return P;
}

std::uint32_t Add(Layout& L,Part P)
{
    const auto Id=L.Next;
    Need(L.Put(P) && L.Index(Id)==L.Count-1,"place component");
    return Id;
}

void Reject(Layout& L,Wire W,const char* Label)
{
    const auto Next=L.Next;
    const auto Count=L.Wires;
    const auto Original=L.Cables;
    Need(!L.WireClear(W) && !L.Connect(W),Label);
    Need(L.Next==Next && L.Wires==Count && L.Cables==Original,"failed connection is atomic");
}

Wire Attach(Layout& L,Wire W)
{
    const auto Next=L.Next;
    const int Count=L.Wires;
    Need(L.WireClear(W) && L.Wires==Count && L.Next==Next,"preview does not install");
    Need(L.Connect(W) && L.Wires==Count+1 && L.Next==Next+1,"commit lead");
    W.Id=Next;
    Need(L.Cables[Count]==W && L.WireClear(W),"installed lead retains both posts");
    return W;
}

void Bench()
{
    Layout L;
    const auto Shaft=Add(L,Make(Kind::Shaft));
    Add(L,Make(Kind::Bearing));
    const auto Gen=Add(L,Make(Kind::Generator));
    const auto Gate=Add(L,At(Kind::Switch,16.,220.));
    const auto Light=Add(L,At(Kind::Lamp,94.,140.));
    auto G=L.Parts[L.Index(Gen)], S=L.Parts[L.Index(Gate)], Bulb=L.Parts[L.Index(Light)];
    const auto Axis=L.Parts[L.Index(Shaft)];
    Need(!Axis.Terminal() && G.Terminal() && Compare(G,Axis).Connected(),"generator is keyed to default shaft");
    Need((G.Post(0)-Vec{-36.,-68.,140.}).Norm()==0. &&
         (G.Post(1)-Vec{-36.,-52.,140.}).Norm()==0.,"generator binding posts");
    for (auto P : {S,Bulb})
    {
        Need(P.Terminal() && P.Length==14. && P.Radius==12. && P.Pos.X==33. &&
             P.Post(0).X==24. && P.Post(1).Y-P.Post(0).Y==16.,"plate housing dimensions");
        P.Pos.Y=Axis.Pos.Y;
        P.Pos.Z=Axis.Pos.Z;
        Need(Compare(P,Axis).Status==State::Block && Compare(Axis,P).Status==State::Block,"no shaft bore");
    }
    // 24 and 84 cm pigtails, then 60 by 80 cm in the front plane.
    Wire Feed{0,Gen,Gate,1,0};
    Need(std::abs(L.LengthM(Feed)-2.08)<1.e-12 && L.LengthM(Feed)==L.LengthM({0,Gate,Gen,0,1}),
         "actual routed metres in either direction");
    const auto Saved=Attach(L,Feed);
    Attach(L,{0,Gate,Light,1,0});
    Attach(L,{0,Light,Gen,1,0});
    const auto Before=L.Cables;
    G.Spin=Tau*.25;
    Need(L.Put(G) && L.WireClear(Saved) && (G.Post(1)-Vec{-36.,-52.,140.}).Norm()==0.,
         "spinning armature does not carry the wires");
    S.Closed=true;
    Need(L.Put(S) && L.Parts[L.Index(Gate)].Closed && L.Cables==Before,"switch operation preserves layout");
    Bulb.Closed=true;
    Need(!L.Put(Bulb) && !L.Parts[L.Index(Light)].Closed,"only switches close");
    Reject(L,{0,Shaft,Light,0,0},"nonterminal");
    Reject(L,{0,Gen,Gen,0,0},"identical post");
    Reject(L,{0,Gen,Gate,-1,1},"invalid source pin");
    Reject(L,{0,Light,Gate,1,2},"invalid destination pin");
    Reject(L,{0,Gen,990,0,1},"unknown endpoint");
    Reject(L,{0,0,Gate,1,1},"missing source");
    for (auto P : {L.Parts[L.Index(Gate)],L.Parts[L.Index(Light)]})
    {
        P.Pos.X=30.;
        Need(P.Fits() && !L.RoutesClear(P) && !L.Put(P),"wired housing cannot leave plate");
        Need(L.Parts[L.Index(P.Id)].Pos.X==33. && L.Cables==Before,"mount edit rollback");
    }
}

void Plate()
{
    for (const auto K : {Kind::Lamp,Kind::Switch})
    {
        Layout L;
        auto P=At(K,40.,140.);
        P.Pos.X=20.;
        const auto Id=Add(L,P);
        const auto G=Add(L,Make(Kind::Generator));
        const Wire W{0,G,Id,1,0};
        Reject(L,W,"unseated plate terminal");
        P.Id=Id;
        P.Tilt=.12;
        Need(L.Put(P),"tilted draft allowed");
        Reject(L,W,"tilted plate terminal");
        P.Pos.X=33.;
        P.Tilt=0.;
        Need(L.Put(P),"seat terminal");
        auto Reversed=P;
        Reversed.Yaw=Tau*.5;
        Need(Reversed.Fits() && L.Put(Reversed),"backward housing fits inside bounds");
        Reject(L,W,"rear-facing post");
        Need(L.Put(P),"turn housing toward leads");
        Attach(L,W);
    }
}

void Junctions()
{
    Layout L;
    const auto A=Add(L,At(Kind::Switch,-96.,80.));
    const auto B=Add(L,At(Kind::Lamp,96.,200.));
    const auto C=Add(L,At(Kind::Switch,-96.,200.));
    const auto D=Add(L,At(Kind::Lamp,96.,80.));
    // Both front runs cross exactly at (-60,0,140). No common post.
    const auto First=Attach(L,{0,A,B,1,0});
    const auto Second=Attach(L,{0,C,D,1,0});
    Need(L.Wires==2 && !First.Uses(C,1) && !First.Uses(D,0) &&
         !Second.Uses(A,1) && !Second.Uses(B,0),"insulated crossing");
    Reject(L,{0,B,A,0,1},"reversed duplicate");
    Reject(L,{0,A,B,1,0},"duplicate");
    const auto Branch=Attach(L,{0,A,D,1,1});
    Need(First.Uses(A,1) && Branch.Uses(A,1) && !First.Uses(A,0),"explicit shared post");
    Reject(L,{0,A,C,1,0},"third source lead");
    Reject(L,{0,C,A,0,1},"third destination lead");
    const auto Jumper=Attach(L,{0,B,B,0,1});
    Need(std::abs(L.LengthM(Jumper)-1.84)<1.e-12,"jumper between distinct posts");
    Reject(L,{0,B,B,1,0},"reversed jumper");
    auto Stale=First;
    Stale.From=0;
    Reject(L,Stale,"changed installed endpoint");
    L.Unplug(-1);
    L.Unplug(L.Wires);
    Need(L.Wires==4,"invalid unplug preserves slots");
    L.Unplug(0);
    Need(L.Wires==3 && L.WireClear(Second) && L.WireClear(Branch),"unplug preserves other ids");
    Reject(L,First,"retired lead");
    const auto Replacement=Attach(L,{0,A,B,1,0});
    Need(Replacement.Id>Jumper.Id && !L.WireClear(First),"no id reuse");
    Need(L.Remove(B) && L.Wires==2 && L.Cables[0]==Second && L.Cables[1]==Branch &&
         L.WireClear(Branch) && L.WireClear(Second),"remove both incident wires and preserve other slots");
}

void Obstructions()
{
    Layout L;
    const auto A=Add(L,At(Kind::Lamp,-88.,140.));
    const auto B=Add(L,At(Kind::Switch,88.,140.));
    const Wire W{0,A,B,1,0}; // y = -80 to +80 on the front plane
    auto Cutter=At(Kind::Shaft,0.,143.59);
    Cutter.Pos.X=-50.;
    const auto Shaft=Add(L,Cutter);
    Reject(L,W,"insulation clips the shaft by 0.01 cm");
    Cutter.Id=Shaft;
    Cutter.Pos.Z=143.61;
    Need(L.Put(Cutter),"move shaft clear");
    const auto WireId=Attach(L,W);
    const auto Next=L.Next;
    Cutter.Pos.Z=143.59;
    Need(!L.RoutesClear(Cutter) && !L.Put(Cutter) && L.Parts[L.Index(Shaft)].Pos.Z==143.61,
         "rejected shaft move leaves lead and shaft intact");
    auto Hub=At(Kind::Brake,-80.,140.);
    Hub.Pos.X=0.;
    Need(!L.RoutesClear(Hub) && !L.Put(Hub),"pigtail crosses a moving collar");
    Hub.Pos.X=21.9;
    Need(!L.Put(Hub),"plug stub cannot enter a second housing");
    Need(L.Next==Next && L.WireClear(WireId),"blocked additions spend no ids");
    Need(L.Remove(Shaft),"remove nearby shaft");
    Hub.Pos={-60.,0.,170.};
    Add(L,Hub);
    auto End=L.Parts[L.Index(A)];
    End.Pos.Z=200.; // moved diagonal passes through that collar
    Need(!L.RoutesClear(End) && !L.Put(End) && L.Parts[L.Index(A)].Pos.Z==140. &&
         L.WireClear(WireId),"rerouting endpoint would cut through a collar");
}

void LoopClearance(Kind K)
{
    for (bool Pigtail : {false,true})
    {
        Layout L;
        auto Q=At(K,-95.,140.);
        Q.Pos.X=Pigtail ? 0. : -60.;
        const auto First=Add(L,Q);
        Q.Pos.Y=95.;
        const auto Last=Add(L,Q);
        const Loop Belt{0,2,{First,Last}};
        const auto A=Add(L,At(Kind::Switch,8.,Pigtail ? 140.+Q.Radius : 60.));
        const auto B=Add(L,At(Kind::Lamp,8.,220.));
        const Wire Lead{0,A,B,0,0};
        Need(L.WireClear(Lead) && L.EvaluatePath(Belt).Engaged,"separately clear routes");
        Layout Other=L;
        Attach(L,Lead);
        const auto Next=L.Next;
        Need(!L.EvaluatePath(Belt).Valid && !L.Fit(Belt) && !L.Routes && L.Next==Next &&
             L.WireClear(L.Cables[0]),"existing lead protects against new loop");
        Need(Other.Fit(Belt),"install moving loop first");
        Reject(Other,Lead,Pigtail ? "pigtail crosses loop" : "front wire crosses loop");
        Need(Other.EvaluatePath(Other.Paths[0]).Engaged,"loop unaffected by failed cable");
    }
}

void Capacity()
{
    Layout L;
    std::uint32_t IDs[14]{};
    for (int I=0;I<14;++I)
        IDs[I]=Add(L,At(Kind::Lamp,-180.+52.*(I%7),70.+120.*(I/7)));
    for (int Pin=0;Pin<2;++Pin)
        for (int I=0;I<12;++I) Attach(L,{0,IDs[I],IDs[(I+1)%12],Pin,Pin});
    Need(L.Wires==MaxWires && L.WireClear(L.Cables.back()),"all slots used");
    const Wire Extra{0,IDs[12],IDs[13],0,0};
    Reject(L,Extra,"free terminals but cable limit reached");
    L.Unplug(7);
    Attach(L,Extra);
}
}

int main()
{
    Bench();
    Plate();
    Junctions();
    Obstructions();
    LoopClearance(Kind::Pulley);
    LoopClearance(Kind::Sprocket);
    Capacity();
    std::puts("PASS terminal geometry, insulated crossings, junctions, clearance, rollback and cable capacity");
}

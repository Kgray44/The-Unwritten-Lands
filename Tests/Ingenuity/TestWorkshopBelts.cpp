#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define EXPECT_BELT(X) do { if (!(X)) {std::fprintf(stderr,"Workshop belts %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)

int main()
{
    const Grant G{53,21,Access::Edit};
    auto Host=std::make_unique<Workbench>();
    auto& W=*Host;
    W.Refresh(G);
    auto Act=[&](Operation Op,Id Item=0)
    {
        const auto Answer=W.Act(G,W.View.Seen,Op,Item);
        if (Answer.Status!=Result::Committed) std::fprintf(stderr,"%s\n",Answer.Detail);
        EXPECT_BELT(Answer.Status==Result::Committed);
    };
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,W.View.Seen,Q);
        if (P.State.Status!=Result::Preview) std::fprintf(stderr,"%s\n",P.State.Detail);
        EXPECT_BELT(P.State.Status==Result::Preview && P.Key.Sequence);
        if (std::holds_alternative<Loop>(Q)) EXPECT_BELT(P.Path && P.Path->Engaged && P.Path->Rest>0.);
        EXPECT_BELT(W.Submit(G,P.Key).Status==Result::Committed);
        EXPECT_BELT(W.Submit(G,P.Key).Why==Reason::NoDraft);
        return P.Item;
    };
    const auto& L=W.View.Installed;
    Act(Operation::Starter);
    const Id Crank=L.Parts[2].Id,A=L.Parts[3].Id,B=L.Parts[4].Id,Generator=L.Parts[7].Id;
    const Loop Original=L.Paths[0];
    EXPECT_BELT(Original.Rest>0. && LoopOn(L,A)==Original.Id && LoopOn(L,B)==Original.Id);
    EXPECT_BELT(!LoopOn(L,Generator) && !LoopOn(L,0) && !LoopOn(L,Original.Id));
    auto Toggle=Make(Kind::Switch);
    Toggle.Pos={33.,55.,205.};
    auto Bulb=Make(Kind::Lamp);
    Bulb.Pos={33.,125.,145.};
    const Id S=Fit(Placement{Toggle}),Lamp=Fit(Placement{Bulb});
    Fit(Wire{0,Generator,S,0,0});
    Fit(Wire{0,S,Lamp,1,0});
    Fit(Wire{0,Lamp,Generator,1,1});
    const auto Cables=L.Cables;
    Act(Operation::Switch,S);
    auto Step=[&](int Frames){for (int I=0;I<Frames;++I) W.Advance(G,1./60.);};
    Step(60);
    EXPECT_BELT(!W.Blade.Pending && W.View.Inspect(S).Shape.Closed);

    // Independent chain on the same board exercises route compaction.
    auto Rim=Make(Kind::Sprocket);
    Rim.Pos={0.,-196.,66.};
    const Id C=Fit(Placement{Rim});
    Rim.Pos.Y+=80.;
    const Id D=Fit(Placement{Rim});
    const Id Chain=Fit(Loop{0,2,{C,D}});
    EXPECT_BELT(LoopOn(L,D)==Chain && L.Routes==2);
    const auto Before=W.View.Seen;
    EXPECT_BELT(W.Can({53,21,Access::Inspect},Before,Operation::Remove,A).Why==Reason::ReadOnly);
    Act(Operation::Remove,A);
    EXPECT_BELT(L.Index(A)<0 && L.Index(B)>=0 && L.Index(Crank)>=0 && L.Routes==1);
    EXPECT_BELT(!LoopOn(L,B) && LoopOn(L,C)==Chain && L.Paths[0].Id==Chain && L.Cables==Cables);
    EXPECT_BELT(W.Act(G,Before,Operation::Remove,B).Why==Reason::Stale);
    Act(Operation::Undo);
    EXPECT_BELT(L.Index(A)>=0 && LoopOn(L,B)==Original.Id && L.Cables==Cables);
    EXPECT_BELT(L.Paths[0].Wheel==Original.Wheel && L.Paths[0].Rest==Original.Rest);
    Act(Operation::Redo);
    EXPECT_BELT(!LoopOn(L,B) && L.Index(A)<0 && L.Cables==Cables);
    Act(Operation::Undo);
    Act(Operation::Remove,C);
    EXPECT_BELT(L.Index(C)<0 && L.Index(D)>=0 && !LoopOn(L,D) && LoopOn(L,A)==Original.Id);
    Act(Operation::Undo);
    EXPECT_BELT(LoopOn(L,C)==Chain && LoopOn(L,D)==Chain);
    Act(Operation::Remove,Generator);
    EXPECT_BELT(L.Wires==1 && L.Cables[0]==Cables[1] && L.Routes==2);
    Act(Operation::Undo);
    EXPECT_BELT(L.Cables==Cables && L.Wires==3 && LoopOn(L,B)==Original.Id);

    auto Run=[&](bool Driven)
    {
        const double Prior=W.C.Power.LightJ;
        Act(Operation::Crank);
        EXPECT_BELT(W.Can(G,W.View.Seen,Operation::Remove,B).Why==Reason::Moving);
        Step(180);
        const auto Input=W.View.Inspect(Crank).Measures.RadPerSec;
        const auto Output=W.View.Inspect(Generator).Measures.RadPerSec;
        const auto Watts=W.View.Inspect(Lamp).Measures.LampW;
        EXPECT_BELT(Input && *Input>0. && Watts && !W.View.Overload);
        if (Driven)
        {
            const int Slot=L.Paths[0].Id==LoopOn(L,A) ? 0 : 1;
            const auto Pull=W.View.TractionN[Slot];
            EXPECT_BELT(Output && std::abs(*Output / *Input-.5)<1.e-9 && Pull && std::abs(*Pull)>1.e-6);
            EXPECT_BELT(*Watts>1. && W.C.Power.LightJ>Prior);
        }
        else EXPECT_BELT(!Output && *Watts==0. && W.C.Power.LightJ==Prior);
        std::printf("loop=%u input=%.6f rad/s lamp=%.6f W residual=%.9g J\n",
            LoopOn(L,A),*Input,*Watts,W.C.Power.Balance(W.C.Network));
        Act(Operation::Crank);
        Step(120);
        EXPECT_BELT(!W.C.Power.Turning && !W.C.Power.Trip && std::abs(W.C.Power.Balance(W.C.Network))<1.e-7);
    };
    Run(true);
    for (const bool Reverse:{false,true})
    {
        const Id Prior=LoopOn(L,B);
        Act(Operation::Remove,Prior);
        EXPECT_BELT(L.Index(A)>=0 && L.Index(B)>=0 && L.Cables==Cables && !LoopOn(L,A));
        EXPECT_BELT(LoopOn(L,D)==Chain && W.Can(G,W.View.Seen,Operation::Remove,Prior).Why==Reason::UnknownPart);
        Run(false);
        const Loop NewBelt{0,2,{Reverse ? B : A,Reverse ? A : B}};
        const auto Candidate=W.Preview(G,W.View.Seen,NewBelt);
        EXPECT_BELT(Candidate.State.Status==Result::Preview);
        const auto Bad=W.Preview(G,W.View.Seen,Loop{0,2,{A,C}});
        EXPECT_BELT(Bad.State.Status==Result::Rejected && !Bad.Key.Sequence);
        EXPECT_BELT(W.Submit(G,Candidate.Key).Status==Result::Rejected && L.Routes==1);
        const Id Refit=Fit(NewBelt);
        EXPECT_BELT(Refit>Prior && LoopOn(L,A)==Refit && LoopOn(L,B)==Refit && L.Cables==Cables);
        EXPECT_BELT(std::abs(L.Paths[1].Rest-Original.Rest)<1.e-8);
        const auto Duplicate=W.Preview(G,W.View.Seen,NewBelt);
        EXPECT_BELT(Duplicate.State.Status==Result::Rejected && L.Routes==2);
        W.ClearDraft();
        Run(true);
    }
    std::puts("PASS incident belt/chain and wire removal, history, independent detachment and both drive directions");
}

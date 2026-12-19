#include "WorkshopContinuity.h"
#include "WorkshopDrive.h"
#include "WireContact.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define REQUIRE_LINE(X) do { if (!(X)) {std::fprintf(stderr,"Continuity %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)

// One move-only resource stands in for a registered mesh. Nodes, sweep,
// contacts, mounts and edits all use the actual bench code.
struct SampleCord
{
    std::uint32_t Id=0;
    Wire Installed{};
    std::unique_ptr<int> Resource;
    Ingenuity::Flex::Span<12> Body;
    Jacket::Sweep<12> Trace;
    Jacket::Point A{},B{};
};

static void Run(bool Trial)
{
    const Grant G{41,57,Access::Edit};
    auto Host=std::make_unique<Workbench>();
    auto& W=*Host;
    W.Refresh(G);
    auto Act=[&](Operation Op,Id Item=0)
    {
        REQUIRE_LINE(W.Act(G,W.View.Seen,Op,Item).Status==Result::Committed);
    };
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,W.View.Seen,Q);
        REQUIRE_LINE(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    Act(Operation::Starter);
    auto Plate=Make(Kind::Switch);
    Plate.Pos={33.,55.,205.};
    REQUIRE_LINE(Fit(Placement{Plate})==11);
    Plate=Make(Kind::Lamp);
    Plate.Pos={33.,125.,145.};
    REQUIRE_LINE(Fit(Placement{Plate})==12);
    REQUIRE_LINE(Fit(Wire{0,8,11,0,0})==13);
    REQUIRE_LINE(Fit(Wire{0,11,12,1,0})==14);
    REQUIRE_LINE(Fit(Wire{0,12,8,1,1})==15);
    const auto Installed=W.C.Built.Cables;

    struct Rack {SampleCord Slots[MaxWires];};
    auto Storage=std::make_unique<Rack>();
    auto& Bank=Storage->Slots;
    Jacket::BenchContinuity View;
    int SerialNumber=0;
    std::uint32_t Shown=0,Removed=0;
    auto Display=[&](bool Ghost=false)
    {
        const auto& L=W.C.Built;
        Jacket::Sleeves Ends(L);
        Removed=0;
        const bool Rebound=View.Bind(G.Binding);
        View.Prepare(Bank,L,Trial,Shown,W.C.GeometryRevision,Ghost || Rebound,
            [&](const SampleCord& Old,int I)
            {
                const auto& Path=Ends.Paths[I];
                return Ends.Valid[I] && Old.Resource && Old.A==Jacket::At(Path.P[2]) && Old.B==Jacket::At(Path.P[3]);
            },[&](Id Item){REQUIRE_LINE(Item>=13 && Item<=15);Removed|=1u<<(Item-13);});
        Shown=W.C.GeometryRevision;
        for (int I=0;I<MaxWires;++I)
        {
            auto& Line=Bank[I];
            if (I>=L.Wires) {Line={};continue;}
            REQUIRE_LINE(Ends.Valid[I]);
            const auto& WireNow=L.Cables[I];
            if (Line.Id!=WireNow.Id)
            {
                Line={};
                Line.Id=WireNow.Id;
                Line.Resource=std::make_unique<int>(++SerialNumber);
            }
            const auto& Path=Ends.Paths[I];
            Line.Installed=WireNow;
            Line.A=Jacket::At(Path.P[2]);
            Line.B=Jacket::At(Path.P[3]);
            Line.Body.SetContacts(Jacket::Nearby(L,I,Line.A,Line.B,Path.FreeCm,WireDetail::Radius,0,&Ends));
            if (!View.Items[I].Retained) Line.Body.Advance(0.,Line.A,Line.B,Path.FreeCm);
        }
    };
    Display();
    REQUIRE_LINE(SerialNumber==3 && View.Items[2].From==-1);
    auto& Blue=Bank[2];
    Blue.Body.Kick({-30.,0.,0.});
    Blue.Body.Advance(1./60.,Blue.A,Blue.B,Jacket::Sleeves(W.C.Built).Paths[2].FreeCm);
    Blue.Trace.Begin(Blue.Body);
    const auto Motion=Blue.Body.Nodes;
    auto CheckSurvivor=[&](int From,int To)
    {
        REQUIRE_LINE(View.Items[To].From==From && View.Items[To].Retained==Trial);
        const auto& Line=Bank[To];
        REQUIRE_LINE(Line.Id==15 && Line.Resource && (*Line.Resource==3)==Trial);
        if (Trial) REQUIRE_LINE(Line.Body.Nodes==Motion && Line.Trace.Old==Motion);
    };
    Act(Operation::Remove,11);
    Display();
    CheckSurvivor(2,0);
    REQUIRE_LINE(Removed==3 && !Bank[1].Resource && !Bank[2].Resource);
    Act(Operation::Undo);
    Display();
    CheckSurvivor(0,2);
    REQUIRE_LINE(W.C.Built.Cables==Installed && !Removed && *Bank[0].Resource>3 && *Bank[1].Resource>3);
    REQUIRE_LINE(View.Items[0].From==-1 && View.Items[1].From==-1 && !View.Items[1].Retained);
    Act(Operation::Remove,14);
    Display();
    CheckSurvivor(2,1);
    REQUIRE_LINE(Removed==2 && View.Items[0].Retained);
    Act(Operation::Undo);
    Display();
    CheckSurvivor(1,2);
    Act(Operation::Redo);
    Display();
    CheckSurvivor(2,1);
    Act(Operation::Undo);
    Display();
    CheckSurvivor(1,2);
    const auto Seen=W.View.Seen;
    REQUIRE_LINE(W.AdjustLead(G,Seen,14,1).Status==Result::Committed);
    REQUIRE_LINE(W.AdjustLead(G,Seen,14,1).Why==Reason::Stale);
    Display();
    REQUIRE_LINE(!View.Items[1].Retained && View.Items[2].Retained);
    Act(Operation::Undo);
    Display();
    REQUIRE_LINE(!View.Items[1].Retained && W.C.Built.Cables==Installed);
    auto Moved=W.C.Built.Parts[W.C.Built.Index(12)];
    Moved.Pos.Y-=1.;
    REQUIRE_LINE(Fit(Placement{Moved})==12);
    Display();
    REQUIRE_LINE(View.Items[0].Retained && !View.Items[1].Retained && !View.Items[2].Retained);
    Act(Operation::Undo);
    Display();
    REQUIRE_LINE(View.Items[0].Retained && !View.Items[1].Retained && !View.Items[2].Retained);
    Act(Operation::Remove,14);
    Act(Operation::Undo); // deletion never reached Present
    Display();
    REQUIRE_LINE(!View.Items[0].Retained && !View.Items[1].Retained && !View.Items[2].Retained);
    Act(Operation::Remove,14);
    Display(true);
    REQUIRE_LINE(!View.Items[1].Retained);
    Act(Operation::Undo);
    REQUIRE_LINE(View.Bind(G.Binding+1));
    Display();
    REQUIRE_LINE(!View.Items[0].Retained && !View.Items[2].Retained);
}

// Exercise the bounded permutation separately from physical placement.
// A left rotation forces a later source through every earlier move.
static void FullBank()
{
    struct Owner {std::uint32_t Id=0;Wire Installed{};int Token=0;};
    Owner Bank[MaxWires]{};
    Layout L;
    L.Wires=MaxWires;
    for (int I=0;I<MaxWires;++I)
    {
        const auto Key=std::uint32_t(I+100);
        Bank[I]={Key,{Key,1,2,1,0,80.},I};
        L.Cables[(I+MaxWires-1)%MaxWires]=Bank[I].Installed;
    }
    Jacket::BenchContinuity View;
    View.Bind(10);
    const auto Match=[](const Owner&,int){return true;};
    const auto Lost=[](Id){std::abort();};
    View.Prepare(Bank,L,true,1,2,false,Match,Lost);
    for (int I=0;I<MaxWires;++I)
    {
        const int Before=(I+1)%MaxWires;
        REQUIRE_LINE(View.Items[I].Retained && View.Items[I].From==Before);
        REQUIRE_LINE(Bank[I].Token==Before && Bank[I].Installed==L.Cables[I]);
    }
    L.Cables[0].From=0;
    View.Prepare(Bank,L,true,2,3,false,Match,Lost);
    REQUIRE_LINE(!View.Items[0].Retained);
    Bank[0].Id=Bank[1].Id;
    View.Prepare(Bank,L,true,3,4,false,Match,Lost);
    REQUIRE_LINE(!View.Items[0].Retained && !View.Items[1].Retained);
}

int main()
{
    Run(false);
    Run(true);
    FullBank();
    std::puts("PASS control and trial, switch and wire removal, Undo/Redo, cuts, movement, gaps, rebind, 24 slots");
}

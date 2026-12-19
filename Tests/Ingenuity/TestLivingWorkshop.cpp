#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

#define CHECKED(X) do { if (!(X)) {std::fprintf(stderr,"Living workshop line %d: %s\n",__LINE__,#X);std::exit(1);} } while (false)
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

static void SamePose(const Part& A,const Part& B)
{
    CHECKED(A.Id==B.Id && A.Type==B.Type && A.Closed==B.Closed);
    CHECKED((A.Pos-B.Pos).Norm()==0. && A.Yaw==B.Yaw && A.Tilt==B.Tilt && A.Spin==B.Spin);
}

// Compare both the installed topology and the actual conductor paths, including
// wire ends in either order. No mounting stub contributes to the cut length.
static void SameInstallation(const Layout& L,const Layout& Expected)
{
    CHECKED(L.Count==Expected.Count && L.Next==Expected.Next && L.Wires==Expected.Wires);
    CHECKED(L.Cables==Expected.Cables && L.Routes==1 && Expected.Routes==1);
    CHECKED(L.Paths[0].Id==Expected.Paths[0].Id && L.Paths[0].Wheel==Expected.Paths[0].Wheel &&
        L.Paths[0].Rest==Expected.Paths[0].Rest);
    for (int I=0;I<L.Count;++I) SamePose(L.Parts[I],Expected.Parts[I]);
    for (int I=0;I<L.Wires;++I)
    {
        const auto& Lead=L.Cables[I];
        CHECKED(Lead.Id && Lead.CutCm>0. && L.WireClear(Lead));
        CHECKED(std::abs(100.*L.LengthM(Lead)-Lead.CutCm)<1.e-6);
        const auto& A=L.Parts[L.Index(Lead.A)];
        const auto& B=L.Parts[L.Index(Lead.B)];
        WireDetail::Lead Curve;
        CHECKED(Curve.Set(A,B,Lead));
        CHECKED((Curve.Path[1]-A.Post(Lead.From)).Norm()<1.e-6);
        CHECKED((Curve.Path[Curve.Tip]-B.Post(Lead.To)).Norm()<1.e-6);
        double Length=0.;
        for (int J=1;J<Curve.Tip;++J) Length+=(Curve.Path[J+1]-Curve.Path[J]).Norm();
        CHECKED(std::abs(Length-Lead.CutCm)<1.e-5);
    }
}

int main()
{
    auto Host=std::make_unique<Workbench>();
    auto& W=*Host;
    const Grant G{102,11,Access::Edit};
    W.Refresh(G);
    auto Act=[&](Operation Op,Id Item=0)
    {
        CHECKED(W.Act(G,W.View.Seen,Op,Item).Status==Result::Committed);
    };
    auto Fit=[&](Request Q)
    {
        const auto P=W.Preview(G,W.View.Seen,Q);
        if (P.State.Status!=Result::Preview) std::fprintf(stderr,"Cannot fit %s\n",P.State.Detail);
        CHECKED(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    Act(Operation::Starter);
    const Id Generator=W.View.Installed.Parts[7].Id;
    auto Toggle=Make(Kind::Switch);
    Toggle.Pos={33.,55.,205.};
    const Id S=Fit(Placement{Toggle});
    Fit(Wire{0,Generator,S,0,0});
    auto Branch=[&](double Y,double Z)
    {
        auto Bulb=Make(Kind::Lamp);
        Bulb.Pos={33.,Y,Z};
        const Id Lamp=Fit(Placement{Bulb});
        Fit(Wire{0,S,Lamp,1,0});
        Fit(Wire{0,Lamp,Generator,1,1});
        CHECKED(CheckPosts(W.View.Installed,{0,Lamp,S,0,1}).Why==Reason::Duplicate);
        return Lamp;
    };
    const Id L=Branch(125.,145.);
    Act(Operation::Switch,S);
    for (int I=0;I<60;++I) W.Advance(G,1./60.);
    CHECKED(!W.Blade.Pending && W.View.Inspect(S).Shape.Closed);
    const double Single=W.C.Network.Generator;
    CHECKED(Single>0. && !W.C.Network.Tripped);

    auto Move=[&](Id Item,Vec Delta)
    {
        const auto Original=W.View.Installed;
        const auto Seen=W.View.Seen;
        auto Target=W.View.Inspect(Item).Shape;
        Target.Pos=Target.Pos+Delta;
        const Placement Drag{Target};
        auto P=W.Preview(G,Seen,Drag);
        CHECKED(P.State.Status==Result::Preview && P.Ghost && P.Item==Item);
        SamePose(*P.Ghost,Target);
        CHECKED(W.Cancel(P.Key).Status==Result::Cancelled);
        CHECKED(W.Submit(G,P.Key).Status==Result::Rejected);
        P=W.Preview(G,Seen,Drag);
        CHECKED(W.Submit({G.Installation,G.Binding+1,Access::Edit},P.Key).Why==Reason::Stale);
        SameInstallation(W.C.Built,Original);
        CHECKED(W.View.Seen==Seen);
        P=W.Preview(G,Seen,Drag);
        CHECKED(P.State.Status==Result::Preview && P.Ghost && P.Item==Item);
        auto Expected=Original;
        Expected.Parts[Expected.Index(Item)]=Target;
        CHECKED(W.Submit(G,P.Key).Status==Result::Committed);
        SameInstallation(W.View.Installed,Expected);
        CHECKED(std::abs(W.C.Network.Generator-Single)<1.e-9);
        CHECKED(W.Preview(G,Seen,Drag).State.Why==Reason::Stale);
        SameInstallation(W.C.Built,Expected);
        Act(Operation::Undo);
        SameInstallation(W.View.Installed,Original);
        Act(Operation::Redo);
        SameInstallation(W.View.Installed,Expected);
    };
    Move(Generator,{1.,0.,0.}); // slide along the keyed shaft
    Move(S,{0.,0.,-1.});
    Move(L,{0.,-1.,0.});

    const auto Wired=W.View.Installed;
    auto Far=W.View.Inspect(L).Shape;
    Far.Pos.Y-=1.;
    const auto Draft=W.Preview(G,W.View.Seen,Placement{Far});
    CHECKED(Draft.State.Status==Result::Preview);
    Far.Pos.Y=220.;
    CHECKED(Far.Fits() && W.Preview(G,W.View.Seen,Placement{Far}).State.Why==Reason::Slack);
    CHECKED(W.Submit(G,Draft.Key).Status==Result::Rejected);
    SameInstallation(W.C.Built,Wired);
    SameInstallation(W.View.Installed,Wired);
    std::puts("PASS connected generator, closed switch and lamp moves, cut lengths, stale, cancel, slack and history");

    Branch(125.,75.);
    CHECKED(W.C.Network.Generator>Single && !W.C.Network.Tripped);
    Branch(125.,220.);
    Branch(185.,120.);
    const auto Four=W.View.Installed;
    CHECKED(Four.Wires==9 && W.View.Inspect(S).Sockets.Items[1].Attached==4);
    CHECKED(W.C.Network.Tripped && W.C.Network.Generator==0.);
    Act(Operation::Remove,S);
    const auto Removed=W.View.Installed;
    CHECKED(Removed.Index(S)<0 && Removed.Wires==4 && !W.C.Network.Tripped);
    for (int I=0;I<4;++I) CHECKED(Removed.Cables[I]==Four.Cables[2+2*I]);
    Act(Operation::Undo);
    SameInstallation(W.View.Installed,Four);
    CHECKED(W.C.Network.Tripped);
    Act(Operation::Redo);
    SameInstallation(W.View.Installed,Removed);
    Act(Operation::Undo);
    Act(Operation::Remove,L);
    CHECKED(W.View.Installed.Index(L)<0 && W.View.Installed.Wires==7);
    CHECKED(W.Can(G,W.View.Seen,Operation::Redo).Status==Result::Rejected);
    Act(Operation::Undo);
    SameInstallation(W.View.Installed,Four);
    std::puts("PASS four shared branches, duplicate guard, overload, selective removal, undo, redo and history fork");
}

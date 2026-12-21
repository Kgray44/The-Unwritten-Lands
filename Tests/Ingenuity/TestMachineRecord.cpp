#include "MachineRecord.h"
#include <cstdio>
#include <cstdlib>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
namespace MR=Ingenuity::Forge::MachineRecord;
#define CHECK_RECORD(X) do { if (!(X)) { std::fprintf(stderr,"Machine record %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

int main()
{
    const Grant G{41,301,Access::Edit},Fresh{41,302,Access::Edit};
    const MR::Key Host{8,12,41,45};
    auto Source=std::make_unique<Workbench>();
    auto& W=*Source;
    W.Refresh(G);
    const auto& Seen=W.View.Seen;
    const auto& L=W.C.Built;
    const auto& M=W.C.Power;
    auto Act=[&](Operation Op,Id Item=0)
    {
        CHECK_RECORD(W.Act(G,Seen,Op,Item).Status==Result::Committed);
    };
    auto Place=[&](Request Q)
    {
        const auto P=W.Preview(G,Seen,Q);
        CHECK_RECORD(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        return P.Item;
    };
    auto Fit=[&](Kind Type,double Y,double Z)
    {
        auto P=Make(Type);
        P.Pos.Y=Y; P.Pos.Z=Z;
        return Place(Placement{P});
    };
    auto Advance=[&](int Seconds)
    {
        for (int I=0;I<Seconds*60;++I) W.Advance(G,1./60.);
    };

    // The actual starter, including its belt. Leave a hole in the ID range.
    Act(Operation::Starter);
    Act(Operation::Remove,Fit(Kind::Lamp,-190.,130.));
    auto Gear=Make(Kind::Gear);
    Gear.Pos={0.,-190.,190.};
    Gear.Yaw=.18; Gear.Tilt=-.14; Gear.Spin=-.33;
    const Id Spare=Place(Placement{Gear});
    const Id Closed=Fit(Kind::Switch,-190.,65.);
    const Id Gen=L.Parts[7].Id;
    const Id Charge=Fit(Kind::Switch,25.,232.);
    const Id Pack=Fit(Kind::Battery,65.,142.);
    const Id Load=Fit(Kind::Switch,125.,190.);
    const Id Lamp=Fit(Kind::Lamp,185.,142.);
    Place(Wire{0,Gen,Charge,0,0});
    Place(Wire{0,Charge,Pack,1,0});
    Place(Wire{0,Pack,Gen,1,1});
    Place(Wire{0,Pack,Load,0,0});
    Place(Wire{0,Load,Lamp,1,0});
    const Id Lead=Place(Wire{0,Lamp,Pack,1,1});
    CHECK_RECORD(W.AdjustLead(G,Seen,Lead,-1,true).Status==Result::Committed);

    MR::Buffer Saved,Pattern;
    Act(Operation::Switch,Closed);
    CHECK_RECORD(!MR::Capture(W,G,Host,Saved));
    Advance(1);
    Act(Operation::Switch,Charge);
    Advance(1);
    Act(Operation::Crank);
    Advance(8);
    CHECK_RECORD(M.StoredJ>0. && M.Turning && !MR::Capture(W,G,Host,Saved));
    Advance(8);
    Act(Operation::Switch,Charge);
    Advance(1);
    Act(Operation::Crank);
    Advance(2);
    CHECK_RECORD(!M.Turning && !M.Electric && M.StoredJ>0. && L.Parts[L.Index(Closed)].Closed);
    CHECK_RECORD(MR::Capture(W,G,Host,Saved) && MR::Blueprint(W,G,Pattern));
    const auto SavedCopy=Saved;
    CHECK_RECORD(!MR::Capture(W,G,{8,12,41,0},Saved) && Saved.Data==SavedCopy.Data && Saved.Size==SavedCopy.Size);

    auto Destination=std::make_unique<Workbench>();
    auto& D=*Destination;
    D.Refresh(Fresh);
    int Calls=0;
    bool Spent=false;
    auto Claim=[&](const MR::Key& K,MR::Bytes File)
    {
        ++Calls;
        if (Spent || K!=Host || !std::equal(File.begin(),File.end(),Saved.View().begin(),Saved.View().end())) return false;
        Spent=true;
        return true;
    };
    auto Reject=[&](MR::Bytes B)
    {
        CHECK_RECORD(!MR::Restore(D,Fresh,Host,B,Claim));
        CHECK_RECORD(!D.C.Built.Count && !D.C.Power.InputJ && D.View.Seen.Revision==1 && !Spent);
    };
    for (const MR::Key Other : {MR::Key{7,12,41,45},MR::Key{8,9,41,45},MR::Key{8,12,42,45},MR::Key{8,12,41,44}})
        CHECK_RECORD(!MR::Restore(D,Fresh,Other,Saved.View(),Claim));
    D.Refresh(G);
    CHECK_RECORD(!MR::Restore(D,G,Host,Saved.View(),Claim));
    D.Refresh(Fresh);
    Reject(Pattern.View());
    Reject(Saved.View().first(Saved.Size-1));
    auto Damage=Saved;
    ++Damage.Size;
    Reject(Damage.View());
    CHECK_RECORD(Saved.Data[4]==1);
    Damage=Saved; Damage.Data[4]=3;
    Reject(Damage.View());
    Damage=Saved; Damage.Data[Saved.Size/2]^=1;
    Reject(Damage.View());

    // Exercise semantic validation independently of the corruption check.
    auto Alter=[&](auto Change)
    {
        MR::Detail::State S;
        MR::Detail::Fields Reader{Saved.View(),nullptr};
        CHECK_RECORD(Reader.Transfer(S,MR::Detail::Form::Installed));
        Change(S);
        MR::Detail::Fields Writer{{},&Damage};
        CHECK_RECORD(Writer.Transfer(S,MR::Detail::Form::Installed));
        Reject(Damage.View());
    };
    Alter([](auto& S){S.Parts.Parts[1].Pos=S.Parts.Parts[6].Pos;});
    Alter([](auto& S){S.Parts.Paths[0].Wheel[1]=S.Parts.Parts[0].Id;});
    Alter([](auto& S){S.Parts.Cables[0].CutCm=.1;});
    Alter([](auto& S){S.Parts.Cables[0].Id=S.Parts.Paths[0].Id;});
    Alter([](auto& S){S.Ledger.CellId=0;});
    Alter([](auto& S){S.Ledger.StoredJ+=1.;});
    Alter([](auto& S){S.Ledger.HeatJ=std::numeric_limits<double>::quiet_NaN();});
    CHECK_RECORD(!Calls);
    Alter([](auto& S){++S.Revision;}); // Structurally valid, different from registered bytes.
    CHECK_RECORD(Calls==1 && !Spent);
    CHECK_RECORD(MR::Restore(D,Fresh,Host,Saved.View(),Claim) && Calls==2 && Spent);

    const auto& Installed=D.C.Built;
    const auto& Paid=D.C.Power;
    CHECK_RECORD(D.View.Seen.Binding==Fresh.Binding && D.C.Revision==W.C.Revision &&
        D.C.GeometryRevision==W.C.GeometryRevision && Installed.Next==L.Next && !D.C.Past && !D.C.Future);
    CHECK_RECORD(Installed.Wires==6 && Installed.Routes==1 && Installed.Paths[0].Rest==L.Paths[0].Rest &&
        Installed.Paths[0].Id==L.Paths[0].Id && Installed.Paths[0].Wheel==L.Paths[0].Wheel);
    for (int I=0;I<L.Wires;++I) CHECK_RECORD(Installed.Cables[I]==L.Cables[I]);
    CHECK_RECORD(Installed.Cables[5].Stock==Copper::Grade::Fine && Installed.Parts[Installed.Index(Closed)].Closed);
    const auto& Shape=Installed.Parts[Installed.Index(Spare)];
    CHECK_RECORD(Shape.Spin==Gear.Spin && Shape.Tilt==Gear.Tilt && Shape.Yaw==Gear.Yaw);
    CHECK_RECORD(Paid.StoredJ==M.StoredJ && Paid.CellId==Pack && Paid.InputJ==M.InputJ &&
        Paid.HeatJ==M.HeatJ && Paid.LightJ==M.LightJ && std::abs(Paid.Balance(D.C.Network))<1.e-7);
    CHECK_RECORD(!MR::Restore(D,Fresh,Host,Saved.View(),Claim) && Calls==2);
    auto Retry=std::make_unique<Workbench>();
    Retry->Refresh(Fresh);
    CHECK_RECORD(!MR::Restore(*Retry,Fresh,Host,Saved.View(),Claim) && Calls==3 && !Retry->C.Built.Count);
    CHECK_RECORD(D.Act(Fresh,D.View.Seen,Operation::Switch,Load).Status==Result::Committed);
    for (int I=0;I<60;++I) D.Advance(Fresh,1./60.);
    CHECK_RECORD(Paid.StoredJ<M.StoredJ && Paid.InputJ==M.InputJ && Paid.LightJ>M.LightJ);
    CHECK_RECORD(!MR::Capture(D,Fresh,Host,Damage));

    for (const Id First:{100u,200u})
    {
        auto Copy=std::make_unique<Workbench>();
        const Grant NewHost{First,First+1,Access::Edit};
        Copy->Refresh(NewHost);
        CHECK_RECORD(!MR::Construct(*Copy,NewHost,First,Saved.View()));
        CHECK_RECORD(!MR::Construct(*Copy,NewHost,1,Pattern.View()));
        CHECK_RECORD(MR::Construct(*Copy,NewHost,First,Pattern.View()));
        const auto& B=Copy->C.Built;
        const auto& Zero=Copy->C.Power;
        CHECK_RECORD(!Zero.InputJ && !Zero.StoredJ && !Zero.LightJ && !Zero.HeatJ && !Zero.Electric);
        CHECK_RECORD(Zero.CellId==B.Parts[L.Index(Pack)].Id && Zero.CellId>=First && B.Index(Pack)<0);
        CHECK_RECORD(B.Paths[0].Wheel[0]==B.Parts[3].Id && B.Paths[0].Rest==L.Paths[0].Rest);
        CHECK_RECORD(B.Cables[5].Id>=First && B.Cables[5].B==Zero.CellId && B.Cables[5].Stock==L.Cables[5].Stock &&
            B.Cables[5].CutCm==L.Cables[5].CutCm && B.Parts[L.Index(Closed)].Closed);
        CHECK_RECORD(!MR::Construct(*Copy,NewHost,First,Pattern.View()));
    }
    std::printf("Machine record V1 %zu bytes, %.6f J restored once, two uncharged builds\n",Saved.Size,M.StoredJ);
}

// Grip168B step 197. Rounded ground and mount samples, the two archived
// 4 m triangles, an illustrative 34 cm bottom sphere and tangent velocity.
// Exercise the real Transfer and Drive. Scene validity still needs UE.
#include "../../Source/UnwrittenLands/Equipment/GrappleTransfer.h"
#include "../../Source/UnwrittenLands/Tether/GroundEdge.h"
#include "../../Source/UnwrittenLands/Tether/FittedLine.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace Edge=Tether::GroundEdge;
namespace L=Ingenuity::LineV1;
namespace M=GrappleMovement;
namespace R=Ingenuity::Reel;
using L::Point;
#define EDGE_OK(...) do {if (!(__VA_ARGS__)) {std::fprintf(stderr,"edge line %d\n",__LINE__); std::exit(1);}} while(false)
Point Unit(Point P){return P*(1./P.Size());}
constexpr Point Corner{5600.,-400.,608.},East{6000.,-400.,564.};
constexpr Point Centre{5648.3889,-399.7479,695.0555};
constexpr Point Hand{10.50,-61.595,72.723};
constexpr double Radius=34.;
enum class Mode { Pass,Missing,Gap,Parallel,Convex,Steep,Short,Blocked,Turn,Thin,Release };

struct Track
{
    Edge::Face Old{7,22,{1,2,3},{Corner,Point{5600.,0.,618.},East},Unit({.11,-.025,1.})};
    Edge::Face Next{7,23,{3,4,1},{East,Point{6000.,-800.,567.},Corner},Unit({.11,.0075,1.})};
    Point At=Centre,V{.655,-1.067,-.11*.655-.025*1.067};
    std::optional<Edge::Crossing> Plan;
    double Cash=11888.516873;
    int Staged=0,Committed=0,Rollbacks=0;
    bool Block=false;
    M::Transfer* Emergency=nullptr;
    L::Line* Rope=nullptr;
    L::Id Ticket=0;
    struct Trial
    {
        Track& Walker;
        L::Proposal P;
        Point Saved,Velocity;
        bool Done=false;
        bool Exact() const
        {
            if (!Walker.Plan) return false;
            EDGE_OK(Walker.Plan->Fits(Walker.Next,P) && P.Ticket!=Walker.Ticket);
            EDGE_OK(P.A.JoinTravelM.Size()>0. && (P.A.TravelM-P.A.JoinTravelM).Size()>0.);
            EDGE_OK(std::abs(Velocity.Dot(Walker.Next.Normal))<1.e-5);
            return !Walker.Block;
        }
        L::FloorJoin Crossing(const L::Frame& F,const L::Proposal& Offered)
        {
            EDGE_OK(Offered.Ticket==P.Ticket && !Walker.Plan);
            Walker.Ticket=P.Ticket;
            Walker.Plan=Edge::Find(Walker.Old,Walker.Next,Saved-Point{0.,0.,90.-Radius},Radius,F,P);
            return Walker.Plan ? Walker.Plan->Split : L::FloorJoin{};
        }
        void Accept()
        {
            Done=true;
            Walker.V=Velocity*.01;
            Walker.Cash-=P.InputJ;
            ++Walker.Committed;
        }
        ~Trial()
        {
            if (!Done) {Walker.At=Saved; ++Walker.Rollbacks;}
        }
    };
    Trial Stage(const L::Proposal& P,Point Delta,Point Speed)
    {
        EDGE_OK(At==Centre && Committed==0 && Rollbacks==Staged);
        ++Staged;
        const auto Saved=At;
        At=At+Delta;
        if (Emergency && Staged==2) EDGE_OK(Rope && Emergency->Release(*Rope));
        return {*this,P,Saved,Speed};
    }
};

void Run(Mode Scenario,bool Wind=false)
{
    Track Body;
    switch (Scenario)
    {
    case Mode::Pass: break;
    case Mode::Release: break;
    case Mode::Missing: Body.Next.Keys[0]=9; break;
    case Mode::Gap: Body.Next.Corners[0].Z+=.001; break;
    case Mode::Parallel: Body.Next.Normal=Body.Old.Normal; break;
    case Mode::Convex: Body.Next.Normal=Unit({.11,-.05,1.}); Body.Next.Corners[1].Z=544.; break;
    case Mode::Steep: Body.Next.Normal=Unit({.11,.12,1.}); Body.Next.Corners[1].Z=612.; break;
    case Mode::Short: Body.Next.Corners[1]={5600.,-400.01,608.000075}; break;
    case Mode::Blocked: Body.Block=true; break;
    case Mode::Turn: Body.Next.Surface=8; break;
    case Mode::Thin: break;
    }
    const auto Kit=R::Inspect(R::Field(),R::Stock(22,11,{31,32,33,34},12000.));
    M::Clearance Seat{{876183355565ULL,4049,1,{}, {5626.803,-516.679,822.441}},3200.,450.,true};
    const auto Mount=Tether::FFittedLine::Mount(Kit,11,Centre+Hand);
    const double Paid=Scenario==Mode::Thin ? (Mount.WorldCm-Seat.Anchor.WorldCm).Size()*.01+.001 : 1.1325610153;
    L::Sample S{{{1,2,3,4,5},195,1},Mount,Seat.Anchor,Paid};
    L::Line Cable;
    EDGE_OK(Cable.Create(S,Kit.ReachM).Ok);
    ++S.Tag.Step;
    EDGE_OK(Cable.Latch(S).Ok);
    M::Transfer Rig;
    EDGE_OK(Rig.Begin(Cable,Kit.Motor,Seat));
    if (Scenario==Mode::Release) {Body.Emergency=&Rig; Body.Rope=&Cable;}
    Rig.Input(true,Wind,false);
    const auto Before=Cable.Read();
    const double Money=Body.Cash;
    const auto Prior=Body.V;
    L::Frame F;
    F.Tag=S.Tag;
    ++F.Tag.Step;
    F.Seconds=L::MaxStepS;
    F.PathClear=true;
    F.A.Motion=L::Mobility::Free;
    F.A.Mount=S.A;
    F.A.OffsetM=Hand*.01;
    F.A.InverseKg=.01;
    F.A.VelocityMs=Prior;
    F.A.AccelerationMs2={0.,0.,-9.80};
    F.GroundNormal=Body.Old.Normal;
    F.B.Motion=L::Mobility::Fixed;
    F.B.Mount=S.B;
    F.AvailableJ=Money;
    const auto Result=Rig.Step(Cable,F,Seat,Body);
    if (Scenario==Mode::Release)
    {
        EDGE_OK(Result==M::Outcome::Released && Rig.ConsumedSeconds()==0.);
        EDGE_OK(Body.Staged==2 && Body.Rollbacks==2 && !Body.Committed && Body.At==Centre && Body.V==Prior);
        EDGE_OK(Cable.Read().Mode==L::Phase::Released && Cable.Read().Current.PaidM==Paid);
        EDGE_OK(Body.Cash==Money && Rig.Read().InputJ==0.);
        return;
    }
    if (Scenario==Mode::Pass)
    {
        EDGE_OK(Result==M::Outcome::Accepted && Rig.ConsumedSeconds()==F.Seconds);
        EDGE_OK(Body.Staged==2 && Body.Rollbacks==1 && Body.Committed==1);
        EDGE_OK(Body.Plan && Body.Plan->Split.Seconds>0. && Body.Plan->Split.Seconds<F.Seconds);
        EDGE_OK(Cable.Read().Current.Tag==F.Tag && (Cable.Read().Current.A.WorldCm-Body.At-Hand).Size()<1.e-6);
        EDGE_OK(Cable.Read().SlackM>0. && Rig.Read().ImpactJ>0. && Rig.Read().TensionN==0.);
        EDGE_OK(std::abs(Money-Body.Cash-Rig.Read().InputJ)<1.e-8 && std::abs(Rig.Read().BalanceJ())<1.e-8);
        EDGE_OK(Wind ? Body.Cash<Money : Body.Cash==Money);
        const double Change=50.*(Body.V.Dot(Body.V)-Prior.Dot(Prior))+9.8*(Body.At.Z-Centre.Z);
        EDGE_OK(std::abs(Change+Rig.Read().ImpactJ)<1.e-7);
        std::printf("Bower join %.9f s, impact %.7f J, debit %.7f J\n",
            Body.Plan->Split.Seconds,Rig.Read().ImpactJ,Rig.Read().InputJ);
    }
    else
    {
        EDGE_OK(Result==M::Outcome::Blocked && Rig.ConsumedSeconds()==0.);
        EDGE_OK(Body.Rollbacks==Body.Staged && Body.Committed==0 && Body.At==Centre && Body.V==Prior);
        EDGE_OK(Cable.Read()==Before && Body.Cash==Money && Rig.Read().BalanceJ()==0.);
        EDGE_OK(Body.Staged==(Scenario==Mode::Blocked ? 2 : 1));
    }
    EDGE_OK(Rig.Release(Cable));
}
}
int main()
{
    for (auto Scenario:{Mode::Pass,Mode::Missing,Mode::Gap,Mode::Parallel,Mode::Convex,Mode::Steep,
                        Mode::Short,Mode::Blocked,Mode::Turn,Mode::Thin}) Run(Scenario);
    Run(Mode::Pass,true);
    Run(Mode::Blocked,true);
    Run(Mode::Release,true);
}

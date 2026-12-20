#pragma once
#include "Engineering/TimberDrag.h"
#include <cstdio>
#include <cstdlib>

// Optional use from the same V6 FirstGrowth check, on the already
// resolved pair. No second forest generator, standing-tree replacement,
// ground rights, actual timber rating, operator brace or head grant.
namespace Ingenuity::Timber::Checks
{
#define CHECK_HAUL(X) do { if (!(X)) { std::fprintf(stderr,"Timber %d: %s\n",__LINE__,#X); std::abort(); } }while(false)
inline void Exercise(const SV::Pair& Pair,bool Reduction)
{
    auto Stock=Reel::Stock(51,23,{101,102,103,104},12000.);
    auto Kit=Stock;
    if (Reduction)
    {
        const Reel::Selection Gears{Reel::Slot::Pair,Reel::Make(205,18),Reel::Make(206,72)};
        CHECK_HAUL(Reel::Preview(Reel::Field(),Stock,Gears,Kit).State==Reel::Result::Ready);
    }
    const auto Report=Reel::Inspect(Reel::Field(),Kit);
    CHECK_HAUL(Report.State==Reel::Result::Ready);
    // Deliberately synthetic mechanical proofs on the actual source pose.
    // Their absence, drift and loss are independent veto cases below.
    Ground Bed{{170.,-210.,10.},{.8,.6,0.},Pair.Generation,419,450.,.42,.32,6200.,1200.};
    const auto& E=Pair.Fallen;
    const auto& Pose=E.Bed.Pose;
    const auto Pin=Bed.OriginCm+Bed.Rotate(Pose.At(.4,0.,Verdant::Arbor::Blowdown::BoreZ))*100.;
    Grip A{{Kit.Owner,Kit.Device,Kit.Revision,{},Pin-Bed.Rotate(Pose.Forward)*400.},3500.,400.,7};
    Grip B{{E.Id,452,Pair.Generation,{40.,0.,23.},Pin},3500.,400.,8};
    LineV1::Line Line;
    LineV1::Sample S{{{1,2,3,4,5},1,1},A.Mount,B.Mount,4.};
    S.B.Component=1;
    CHECK_HAUL(Line.Create(S,Report.ReachM).Ok);
    S.B=B.Mount; ++S.Tag.Step; ++S.Tag.Route;
    CHECK_HAUL(Line.Latch(S).Ok);
    Haul Pull;
    auto Loose=Bed;
    Loose.NormalLimitN=100.;
    CHECK_HAUL(!Pull.Bind(Line,Pair,Loose,A,B,Kit));
    auto Other=Pair;
    Other.Fallen.Id=SV::SoftMaple;
    CHECK_HAUL(!Pull.Bind(Line,Other,Bed,A,B,Kit));
    Other=Pair;
    Other.Fallen.Past.Stage=Verdant::Relics::Phase::Soft;
    CHECK_HAUL(!Pull.Bind(Line,Other,Bed,A,B,Kit));
    CHECK_HAUL(Pull.Bind(Line,Pair,Bed,A,B,Kit));
    double GroundJ=0.,PeakN=0.;
    for (int I=0;I<(Reduction ? 18 : 1);++I)
    {
        auto Tag=Line.Read().Current.Tag;
        ++Tag.Step;
        const auto Before=Line.Read();
        const auto DrumJ=Pull.Ledger().InputJ;
        const auto Q=Pull.Propose(Line,Tag,Pair,Bed,A,B,Kit,LineV1::Command::Wind,LineV1::MaxStepS,Kit.EnergyJ);
        CHECK_HAUL(Q && std::abs(Q->ResidualJ())<1.e-6);
        const auto& P=Q->Pull;
        CHECK_HAUL(P.Ticket && P.TensionN>=0. && P.InputJ>=0. && P.InputJ<=Kit.EnergyJ);
        if (!Reduction)
            CHECK_HAUL(Q->BreakawayN>Report.DriveN && P.TensionN<=Report.DriveN+1.e-6 &&
                P.Status==LineV1::Response::Stalled && P.InputJ==0.);
        CHECK_HAUL(!Pull.Propose(Line,Tag,Pair,Bed,A,B,Kit,LineV1::Command::Wind,LineV1::MaxStepS,Kit.EnergyJ));
        LineV1::Acceptance Accept{Tag,P.Ticket,P.A,P.B,P.InputJ};
        Evidence Proof{Tag,E.Id,Pair.Generation,Bed.Contact,B.Revision,A.Revision,P.Ticket,Q->FromM,Q->ToM,P.InputJ,
            true,true,true,true,true,true,true,true,true};
        auto Try=[&](const Evidence& Check){return Pull.Commit(Line,Pair,Bed,A,B,Kit,Accept,Check);};
        for (auto Veto:{&Evidence::Current,&Evidence::Unoccupied,&Evidence::Detached,&Evidence::PathClear,
                        &Evidence::KeelSupported,&Evidence::BodySweep,&Evidence::BraceHeld,&Evidence::GripSeated,
                        &Evidence::Reserved})
        {
            auto Bad=Proof;
            Bad.*Veto=false;
            CHECK_HAUL(!Try(Bad));
        }
        auto Bad=Proof; ++Bad.Generation;
        CHECK_HAUL(!Try(Bad));
        auto Debit=Accept;
        Debit.DebitJ+=.01;
        CHECK_HAUL(!Pull.Commit(Line,Pair,Bed,A,B,Kit,Debit,Proof));
        auto Drift=Pair; Drift.Fallen.Keel[7].Floor.Z+=.001;
        CHECK_HAUL(!Pull.Commit(Line,Drift,Bed,A,B,Kit,Accept,Proof));
        CHECK_HAUL(Line.Read()==Before && Pull.Ledger().InputJ==DrumJ);
        if (!I)
        {
            CHECK_HAUL(Pull.Cancel(Tag,P.Ticket) && !Try(Proof) && Line.Read()==Before);
            const auto Retry=Pull.Propose(Line,Tag,Pair,Bed,A,B,Kit,LineV1::Command::Wind,LineV1::MaxStepS,Kit.EnergyJ);
            CHECK_HAUL(Retry && Retry->Pull.Ticket!=P.Ticket && !Try(Proof));
            Accept.Ticket=Retry->Pull.Ticket;
            CHECK_HAUL(!Try(Proof));
            Proof.Ticket=Accept.Ticket;
        }
        CHECK_HAUL(Try(Proof) && !Try(Proof));
        Kit.EnergyJ-=P.InputJ;
        B.Mount=Line.Read().Current.B;
        PeakN=std::max(PeakN,P.TensionN);
        GroundJ+=Q->FrictionJ+Q->PotentialJ;
        CHECK_HAUL(std::abs(Pull.Ledger().BodyJ-GroundJ-.5*Bed.Kg*Pull.SpeedMs()*Pull.SpeedMs())<1.e-5);
        CHECK_HAUL(std::abs(Pull.Ledger().BalanceJ())<1.e-6 && std::abs(12000.-Kit.EnergyJ-Pull.Ledger().InputJ)<1.e-7);
    }
    if (Reduction) CHECK_HAUL(Pull.TravelM()>.001 && Pull.SpeedMs()>0. && Kit.EnergyJ<12000.);
    else CHECK_HAUL(Pull.TravelM()<1.e-8 && Pull.SpeedMs()<1.e-7 && Kit.EnergyJ==12000.);
    const auto Last=Line.Read().Current;
    auto Next=Last.Tag; ++Next.Step;
    CHECK_HAUL(Pull.Propose(Line,Next,Pair,Bed,A,B,Kit,LineV1::Command::Wind,LineV1::MaxStepS,Kit.EnergyJ));
    const double Speed=Pull.SpeedMs();
    CHECK_HAUL(Pull.Release(Line,Last.Tag) && Pull.SpeedMs()==Speed && Line.Read().Mode==LineV1::Phase::Released);
    CHECK_HAUL(std::abs(Pull.Ledger().BalanceJ())<1.e-6);
    std::printf("Timber event %llu %.0f:1 fixture %.8f m %.6f m/s peak %.4f N debit %.8f J residual %.3g J\n",
        static_cast<unsigned long long>(E.Id),Report.Reduction,Pull.TravelM(),Speed,PeakN,Pull.Ledger().InputJ,Pull.Ledger().BalanceJ());
}
inline void Compare(const SV::Pair& Pair)
{
    CHECK_HAUL(Pair.Fallen.Id==SV::MapleLog);
    Exercise(Pair,false);
    Exercise(Pair,true);
}
#undef CHECK_HAUL
}

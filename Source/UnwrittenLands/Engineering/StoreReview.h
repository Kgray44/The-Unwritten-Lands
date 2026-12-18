#pragma once

#include "StoreDrive.h"
#include "Channel.h"
#include "Record.h"

namespace Ingenuity
{
inline bool ReviewExchange()
{
    using Store=FStoreDrive::Store;
    const FGuid World(11,1,1,1),High(22,1,1,1),Low(33,1,1,1);
    Store A{World,High,0,900000000,1000000000,1.5,1.};
    Store B{World,Low,0,100000000,1000000000,0.,1.};
    const FGuid Device(55,1,1,1),Installation(66,1,1,1),Foreign(77,1,1,1);
    const auto Reverse=StoreDetail::Stage(B,A,1.,.02);
    if (!Reverse || Reverse->Water.FlowM3s>=0. || Reverse->Water.NetHeadM>=0. ||
        Reverse->Water.ShaftJ<=0. || Reverse->Accepted.SignedUL>=0. ||
        Reverse->A.VolumeUL<=B.VolumeUL || Reverse->B.VolumeUL>=A.VolumeUL) return false;
    Machine M;
    for (int N=0;N<3;++N) M.Command(Action::Snap);
    M.Command(Action::Open);
    FStoreDrive Link(World,Device,Installation,A,B,M);
    auto Deny=[&](FStoreDrive::FTicket Wrong)
    {
        const auto Bound=Link.Current();
        const auto OldA=A,OldB=B;
        const double Speed=M.Speed,Height=M.Height,Loss=M.LostJ;
        return !Link.Advance(Wrong) && Link.Current()==Bound &&
            A.Revision==OldA.Revision && B.Revision==OldB.Revision &&
            A.VolumeUL==OldA.VolumeUL && B.VolumeUL==OldB.VolumeUL &&
            M.Speed==Speed && M.Height==Height && M.LostJ==Loss;
    };
    for (auto Field : {&FStoreDrive::FTicket::World,&FStoreDrive::FTicket::Device,
                       &FStoreDrive::FTicket::Installation,&FStoreDrive::FTicket::Upper,
                       &FStoreDrive::FTicket::Lower})
    {
        auto Wrong=Link.Current();
        Wrong.*Field=Foreign;
        if (!Deny(Wrong)) return false;
    }
    for (auto Field : {&FStoreDrive::FTicket::Step,&FStoreDrive::FTicket::RevisionA,
                       &FStoreDrive::FTicket::RevisionB})
    {
        auto Wrong=Link.Current();
        ++(Wrong.*Field);
        if (!Deny(Wrong)) return false;
    }
    const auto First=Link.Current();
    ++A.Revision;
    if (!Deny(First)) return false;
    --A.Revision;
    // Force candidate rejection after the paired commit on copies. The
    // actual donor, receiver, shaft and ticket must still be reusable.
    M.Angle=std::nextafter(1.e10,0.);
    if (!M.Command(Action::Open) || !M.Valid() || !Deny(First) ||
        M.Angle!=std::nextafter(1.e10,0.) || !M.Command(Action::Close)) return false;
    M.Angle=0.;
    double AvailableJ=0.,AcceptedJ=0.;
    auto Accept=[&]()
    {
        const int64 Before=A.VolumeUL;
        const double Angle=M.Angle;
        const auto Ticket=Link.Current();
        if (!Link.Advance(Ticket) || Link.Current().Step!=Ticket.Step+1 ||
            A.VolumeUL+B.VolumeUL!=1000000000) return false;
        const auto& Water=M.Meter.Water;
        const double Moved=double(Before-A.VolumeUL)/1.e9;
        const double Work=M.Meter.ShaftW*M.Step;
        if (FMath::Abs(Water.FlowM3s*M.Step-Moved)>1.e-15 ||
            FMath::Abs(Water.ShaftJ-9806.65*Moved*Water.NetHeadM*.70)>1.e-9 ||
            FMath::Abs(Work-M.Meter.DriveNm*(M.Angle-Angle))>1.e-9 ||
            Work<0. || Work>Water.ShaftJ+1.e-9) return false;
        AvailableJ+=Water.ShaftJ;
        AcceptedJ+=Work;
        return true;
    };
    if (!Accept() || M.Speed!=0. || M.Meter.Water.FlowM3s<=0. || AcceptedJ!=0. || !Deny(First)) return false;
    M.Command(Action::Open);
    M.Command(Action::Open);
    M.Command(Action::Open);
    for (int N=0;N<120;++N) if (!Accept()) return false;
    if (M.Height<.2 || M.Speed<=0.) return false;
    M.Command(Action::Brake);
    const auto Sealed=Link.Current();
    if (!Accept() || !Deny(Sealed) || A.Revision!=Sealed.RevisionA || B.Revision!=Sealed.RevisionB ||
        M.Meter.Water.ShaftJ!=0. || M.Meter.Water.FlowM3s!=0.) return false;
    UE_LOG(LogTemp,Display,TEXT("INGENUITY PortV1 binding=1 replay=1 mismatch=1 atomic=1 zero=1"));
    const double DeliveredJ=M.Height*M.Weight;
    const double ReleasedJ=PotentialJ(FTanks{})-PotentialJ(M.Tanks);
    if (DeliveredJ>AcceptedJ || AcceptedJ>AvailableJ || AvailableJ>ReleasedJ ||
        FMath::Abs(ReleasedJ-M.LostJ-DeliveredJ)>1.e-7) return false;
    UE_LOG(LogTemp,Display,TEXT("INGENUITY work litres=%.6f drop_J=%.6f available_J=%.6f shaft_J=%.6f lift_J=%.6f losses_J=%.6f"),
        double(900000000-A.VolumeUL)/1.e6,ReleasedJ,AvailableJ,AcceptedJ,DeliveredJ,M.LostJ);
    UE_LOG(LogTemp,Display,TEXT("INGENUITY PortV1 mass_uL=%lld rise_m=%.5f residual_J=%.12f"),
        static_cast<long long>(A.VolumeUL+B.VolumeUL),M.Height,M.ResidualJ());

    // Two ordered diversions compete for the last 3 litres. Re-rate using
    // the first receipt, never cache the first request for the second edge.
    A.VolumeUL=3000000;
    B.VolumeUL=1000000000;
    const auto Full=StoreDetail::Stage(A,B,1.,1.);
    if (!Full || Full->Water.FlowM3s!=0.) return false;
    B.VolumeUL=0;
    for (int Side=0;Side<2;++Side)
    {
        Store X=A,Y=B;
        (Side==0 ? X : Y).Revision=MAX_uint64-1;
        if (StoreDetail::Stage(X,Y,1.,1.)) return false;
    }
    Store Other{World,FGuid(44,1,1,1),0,0,1000000000,0.,1.};
    const uint64 Initial=A.Revision;
    auto Divert=[&](Store& Sink,uint64 Seen,double Limit,int64 Expected)
    {
        const auto Flow=RequestChannel({double(A.VolumeUL)/1.e9,double(Sink.VolumeUL)/1.e9,1.5,0.},1.,1.);
        if (!Flow.Valid) return false;
        const auto Result=Confluence::PortV1::Commit(A,Sink,
            {World,High,Sink.Id,Seen,Sink.Revision,1.,Flow.SignedM3s,Limit,0.,0.});
        return Result && Result->AvailableJ==0. && Result->SignedUL==Expected;
    };
    // Throttle the first edge to 2 L. A stale second request must leave
    // its independent receiver untouched. Re-rate for the last litre.
    if (!Divert(B,Initial,.002,2000000) || A.VolumeUL!=1000000) return false;
    if (Confluence::PortV1::Commit(A,Other,
        {World,High,Other.Id,Initial,Other.Revision,1.,.003,.025,0.,0.})) return false;
    if (Other.VolumeUL || Other.Revision || A.VolumeUL!=1000000 || A.Revision!=Initial+1) return false;
    if (!Divert(Other,A.Revision,.025,1000000) || !Divert(B,A.Revision,.025,0)) return false;
    return A.VolumeUL==0 && B.VolumeUL==2000000 && Other.VolumeUL==1000000;
}
}

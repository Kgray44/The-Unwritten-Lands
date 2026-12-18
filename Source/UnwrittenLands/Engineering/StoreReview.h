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
    FStoreDrive Link{World,High,Low,0,0};
    const auto Reverse=FStoreDrive{World,Low,High,0,0}.Admit(B,A,1.,.02);
    if (!Reverse || Reverse->FlowM3s>=0. || Reverse->NetHeadM>=0. || Reverse->ShaftJ<=0.) return false;
    if (Link.Admit(A,B,1.,.02) || A.Revision!=1 || B.Revision!=1) return false;
    A.VolumeUL=900000000;
    B.VolumeUL=100000000;
    Machine M;
    uint64 Clock=0;
    double AvailableJ=0.,AcceptedJ=0.;
    auto Accept=[&]()
    {
        const int64 Before=A.VolumeUL;
        const double Angle=M.Angle;
        if (!Link.Advance(A,B,M,Clock) || A.VolumeUL+B.VolumeUL!=1000000000) return false;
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
    for (int N=0;N<3;++N) M.Command(Action::Snap);
    M.Command(Action::Open);
    if (Link.Advance(A,B,M,Clock) || Clock || M.LostJ!=0.) return false;
    Link.RevisionA=Link.RevisionB=1;
    if (!Accept() || M.Speed!=0. || M.Meter.Water.FlowM3s<=0. || AcceptedJ!=0.) return false;
    if (Link.Advance(A,B,M,Clock) || Clock!=1 || A.Revision!=2) return false;
    M.Command(Action::Open);
    M.Command(Action::Open);
    M.Command(Action::Open);
    for (int N=0;N<120;++N)
    {
        Link={World,High,Low,A.Revision,B.Revision,Clock};
        if (!Accept()) return false;
    }
    if (M.Height<.2 || M.Speed<=0.) return false;
    M.Command(Action::Brake);
    Link={World,High,Low,A.Revision,B.Revision,Clock};
    if (!Accept() || Link.Advance(A,B,M,Clock)) return false;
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
    const auto Full=FStoreDrive{World,High,Low,A.Revision,B.Revision}.Admit(A,B,1.,1.);
    if (!Full || Full->FlowM3s!=0.) return false;
    B.VolumeUL=0;
    for (int Side=0;Side<2;++Side)
    {
        Store X=A,Y=B;
        (Side==0 ? X : Y).Revision=MAX_uint64-1;
        const FStoreDrive Last{World,High,Low,X.Revision,Y.Revision};
        if (Last.Admit(X,Y,1.,1.) || X.Revision!=Last.RevisionA || Y.Revision!=Last.RevisionB ||
            X.VolumeUL!=A.VolumeUL || Y.VolumeUL!=B.VolumeUL) return false;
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

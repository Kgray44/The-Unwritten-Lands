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
    for (int N=0;N<3;++N) M.Command(Action::Snap);
    M.Command(Action::Open);
    if (Link.Advance(A,B,M,Clock) || Clock || M.LostJ!=0.) return false;
    Link.RevisionA=Link.RevisionB=1;
    if (!Link.Advance(A,B,M,Clock) || M.Speed!=0. || M.Meter.Water.FlowM3s<=0.) return false;
    if (Link.Advance(A,B,M,Clock) || Clock!=1 || A.Revision!=2) return false;
    M.Command(Action::Open);
    M.Command(Action::Open);
    M.Command(Action::Open);
    for (int N=0;N<120;++N)
    {
        Link={World,High,Low,A.Revision,B.Revision,Clock};
        if (!Link.Advance(A,B,M,Clock) || A.VolumeUL+B.VolumeUL!=1000000000) return false;
    }
    if (M.Height<.2 || M.Speed<=0.) return false;
    M.Command(Action::Brake);
    Link={World,High,Low,A.Revision,B.Revision,Clock};
    if (!Link.Advance(A,B,M,Clock) || Link.Advance(A,B,M,Clock)) return false;
    UE_LOG(LogTemp,Display,TEXT("INGENUITY PortV1 mass_uL=%lld rise_m=%.5f residual_J=%.12f"),
        static_cast<long long>(A.VolumeUL+B.VolumeUL),M.Height,M.ResidualJ());

    // Two ordered diversions compete for the last 3 litres. Re-rate using
    // the first receipt, never cache the first request for the second edge.
    A.VolumeUL=3000000;
    B.VolumeUL=1000000000;
    const auto Full=FStoreDrive{World,High,Low,A.Revision,B.Revision}.Admit(A,B,1.,1.);
    if (!Full || Full->FlowM3s!=0.) return false;
    B.VolumeUL=0;
    for (int N=0;N<2;++N)
    {
        const auto Flow=RequestChannel({double(A.VolumeUL)/1.e9,double(B.VolumeUL)/1.e9,1.5,0.},1.,1.);
        if (!Flow.Valid) return false;
        const auto Result=Confluence::PortV1::Commit(A,B,
            {World,High,Low,A.Revision,B.Revision,1.,Flow.SignedM3s,.025,0.,0.});
        if (!Result || Result->AvailableJ!=0. || Result->SignedUL!=(N==0 ? 3000000 : 0)) return false;
    }
    return A.VolumeUL==0 && B.VolumeUL==3000000;
}
}

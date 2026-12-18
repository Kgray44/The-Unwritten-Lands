#pragma once

#include "../Hydrology/PortV1.h"
#include "Machine.h"

namespace Ingenuity
{
namespace StoreDetail
{
using Store=Confluence::PortV1::FStore;
using Receipt=Confluence::PortV1::FReceipt;

// A dry run on copies. The two stores are open to air, with unit areas
// and a shared elevation datum. The primed pressure line stays internal.
struct FTrial
{
    Store A, B;
    Receipt Accepted;
    FWaterStep Water;
};

inline bool FitsTank(const Store& S)
{
    return Confluence::PortV1::Valid(S) && S.CapacityUL==1000000000 &&
        S.AreaM2==1. && S.FloorM>=0. && S.FloorM<=2.5;
}

inline bool Matches(const Store& Before,const Store& After,uint64 Revision,int64 InflowUL)
{
    return FitsTank(After) && After.World==Before.World && After.Id==Before.Id &&
        After.FloorM==Before.FloorM && After.Revision==Revision &&
        Revision==Before.Revision+uint64(InflowUL!=0) && After.VolumeUL==Before.VolumeUL+InflowUL;
}

// Check the receipt independently against both observed ledger changes.
// Never use requested flow or the pre-commit estimate as delivered work.
inline bool Consistent(const Store& A,const Store& B,const Confluence::PortV1::FRequest& Request,
                       const FTrial& Trial)
{
    const auto& R=Trial.Accepted;
    if (!FitsTank(A) || !FitsTank(B) || A.Id==B.Id || A.World!=B.World ||
        Request.World!=A.World || Request.A!=A.Id || Request.B!=B.Id ||
        Request.RevisionA!=A.Revision || Request.RevisionB!=B.Revision ||
        R.World!=A.World || R.A!=A.Id || R.B!=B.Id ||
        R.SignedUL < -B.VolumeUL || R.SignedUL>A.VolumeUL ||
        !Matches(A,Trial.A,R.RevisionA,-R.SignedUL) || !Matches(B,Trial.B,R.RevisionB,R.SignedUL) ||
        !FMath::IsFinite(R.SignedM3) || !FMath::IsFinite(R.SignedM3s) ||
        !FMath::IsFinite(R.NetHeadM) || !FMath::IsFinite(R.AvailableJ) ||
        !FMath::IsFinite(Request.SignedM3s) || !(Request.Seconds>0. && Request.Seconds<=1.) ||
        !(Request.LossM>=0. && Request.LossM<=3.5) || Request.LimitM3s!=.025 || Request.Efficiency!=.70)
        return false;
    const double V=double(R.SignedUL)/1.e9;
    if (R.SignedM3!=V || R.SignedM3s!=V/Request.Seconds ||
        V*Request.SignedM3s<0. || FMath::Abs(V)>Request.Seconds*
            FMath::Min(Request.LimitM3s,FMath::Abs(Request.SignedM3s))) return false;
    if (R.SignedUL==0) return R.NetHeadM==0. && R.AvailableJ==0.;
    const double Start=(A.FloorM-B.FloorM)+double(A.VolumeUL-B.VolumeUL)/1.e9;
    const double Net=FMath::Sign(V)*Start-Request.LossM-FMath::Abs(V);
    const double Budget=WaterDetail::WeightNPerM3*FMath::Abs(V)*Net*Request.Efficiency;
    return Net+1.e-12>=FMath::Abs(V) && R.NetHeadM>0. && R.AvailableJ>=0. &&
        FMath::Abs(R.NetHeadM-Net)<1.e-12 && FMath::Abs(R.AvailableJ-Budget)<1.e-9;
}

inline TOptional<FTrial> Stage(const Store& A,const Store& B,double Opening,double Dt)
{
    if (!FitsTank(A) || !FitsTank(B)) return {};
    FTanks Estimate{double(A.VolumeUL)/1.e9,double(B.VolumeUL)/1.e9,A.FloorM,B.FloorM};
    const double Start=Estimate.HeadM();
    const auto Demand=Turbine(Estimate,Opening,Dt);
    if (!Demand.Valid) return {};
    const double Loss=FMath::Abs(Demand.HeadM-Demand.NetHeadM);
    const Confluence::PortV1::FRequest Request{
        A.World,A.Id,B.Id,A.Revision,B.Revision,Dt,Demand.FlowM3s,.025,Loss,.70};
    FTrial Trial{A,B,{},{}};
    const auto Result=Confluence::PortV1::Commit(Trial.A,Trial.B,Request);
    if (!Result) return {};
    Trial.Accepted=*Result;
    if (!Consistent(A,B,Request,Trial)) return {};
    auto& R=Trial.Water;
    R.Valid=true;
    R.FlowM3s=Result->SignedM3s;
    R.HeadM=Start-Result->SignedM3;
    R.NetHeadM=FMath::Sign(R.FlowM3s)*Result->NetHeadM;
    R.VelocityMs=R.FlowM3s/WaterDetail::PipeM2;
    R.PressurePa=WaterDetail::WeightNPerM3*R.HeadM;
    R.ShaftJ=Result->AvailableJ;
    R.DeltaPotentialJ=-Result->SignedM3*R.PressurePa;
    R.LossJ=-R.DeltaPotentialJ-R.ShaftJ;
    if (R.LossJ<0.) return {};
    return Trial;
}
}

// One host-owned installation per device. Bind from canonical host state,
// never from an incoming ticket. The host serializes controls and steps,
// keeps these references alive and issues a fresh installation on reload.
// No independent local Advance or pump while these stores own the water.
struct FStoreDrive
{
    using Store=Confluence::PortV1::FStore;
    struct FTicket
    {
        FGuid World, Device, Installation, Upper, Lower;
        uint64 RevisionA, RevisionB, Step;
        bool operator==(const FTicket&) const = default;
    };

    FStoreDrive(FGuid World,FGuid Device,FGuid Installation,Store& High,Store& Low,Machine& Rig,
                uint64 FirstStep=0)
        : Bound{World,Device,Installation,High.Id,Low.Id,High.Revision,Low.Revision,FirstStep},
          A(High),B(Low),M(Rig) {}
    FStoreDrive(const FStoreDrive&)=delete;
    FStoreDrive& operator=(const FStoreDrive&)=delete;

    FTicket Current() const { return Bound; }

    bool Advance(const FTicket& Ticket)
    {
        if (Ticket!=Bound || Bound.Step==MAX_uint64 || &A==&B ||
            A.World!=Bound.World || B.World!=Bound.World || A.Id!=Bound.Upper || B.Id!=Bound.Lower ||
            A.Revision!=Bound.RevisionA || B.Revision!=Bound.RevisionB ||
            !M.Valid() || M.Parts<3 || M.Mode==ReturnPump || M.Mode==Centrifugal ||
            M.Motion.Pump.Speed!=0. || M.Wind || M.Debt!=0. ||
            A.FloorM!=M.Tanks.UpperBaseM || B.FloorM!=M.Tanks.LowerBaseM ||
            double(A.VolumeUL)/1.e9!=M.Tanks.UpperM3 || double(B.VolumeUL)/1.e9!=M.Tanks.LowerM3) return false;
        const FGuid Ids[]={Bound.World,Bound.Device,Bound.Installation,Bound.Upper,Bound.Lower};
        for (int I=0;I<5;++I)
        {
            if (!Ids[I].IsValid()) return false;
            for (int J=0;J<I;++J) if (Ids[I]==Ids[J]) return false;
        }
        Machine Next=M;
        // Stage the moving gate with the fluid. Rejection must not advance
        // the linkage, its velocity, the drive or either store revision.
        const auto Trial=StoreDetail::Stage(A,B,Next.MoveControls(M.Step),M.Step);
        if (!Trial) return false;
        Next.Tanks.UpperM3=double(Trial->A.VolumeUL)/1.e9;
        Next.Tanks.LowerM3=double(Trial->B.VolumeUL)/1.e9;
        Next.Drive(M.Step,-1.,Trial->Water);
        const double Work=Next.Meter.ShaftW*M.Step;
        if (!Next.Valid() || !(Work>=0. && Work<=Trial->Accepted.AvailableJ+1.e-9)) return false;

        // Nothing externally visible changes until every test succeeds.
        M=Next;
        A=Trial->A;
        B=Trial->B;
        Bound.RevisionA=A.Revision;
        Bound.RevisionB=B.Revision;
        ++Bound.Step; // zero-flow ticks may still coast the flywheel
        return true;
    }

private:
    FTicket Bound;
    Store& A;
    Store& B;
    Machine& M;
};
}

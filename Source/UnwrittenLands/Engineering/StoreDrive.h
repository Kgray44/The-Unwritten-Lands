#pragma once

#include "../Hydrology/PortV1.h"
#include "Machine.h"

namespace Ingenuity
{
// These vented boundary stores are a different admission path from a local
// closed rig. The primed line is internal. Never connect a pressure socket
// directly to a free surface. No estimate from a point sample is accepted.
struct FStoreDrive
{
    using Store=Confluence::PortV1::FStore;
    FGuid World, Upper, Lower;
    uint64 RevisionA, RevisionB;
    uint64 ExpectedStep=0;

    static bool FitsTank(const Store& S)
    {
        return Confluence::PortV1::Valid(S) && S.CapacityUL==1000000000 &&
            S.AreaM2==1. && S.FloorM>=0. && S.FloorM<=2.5;
    }

    TOptional<FWaterStep> Admit(Store& A, Store& B, double Opening, double Dt) const
    {
        if (!FitsTank(A) || !FitsTank(B)) return {};
        FTanks Trial{double(A.VolumeUL)/1.e9,double(B.VolumeUL)/1.e9,A.FloorM,B.FloorM};
        const double Start=Trial.HeadM();
        const auto Demand=Turbine(Trial,Opening,Dt);
        if (!Demand.Valid) return {};
        // Older PortV1 implementations can increment a readable revision
        // into the invalid sentinel. Preserve the last usable pair.
        if (Demand.FlowM3s!=0. && (A.Revision==MAX_uint64-1 || B.Revision==MAX_uint64-1)) return {};
        const double Loss=FMath::Abs(Demand.HeadM-Demand.NetHeadM);
        const auto Receipt=Confluence::PortV1::Commit(A,B,
            {World,Upper,Lower,RevisionA,RevisionB,Dt,Demand.FlowM3s,.025,Loss,.70});
        if (!Receipt) return {};
        FWaterStep R;
        R.Valid=true;
        R.FlowM3s=Receipt->SignedM3s;
        R.HeadM=Start-Receipt->SignedM3;
        R.NetHeadM=FMath::Sign(R.FlowM3s)*Receipt->NetHeadM;
        R.VelocityMs=R.FlowM3s/WaterDetail::PipeM2;
        R.PressurePa=WaterDetail::WeightNPerM3*R.HeadM;
        R.ShaftJ=Receipt->AvailableJ;
        R.DeltaPotentialJ=-Receipt->SignedM3*R.PressurePa;
        R.LossJ=-R.DeltaPotentialJ-R.ShaftJ;
        return R;
    }

    // Host serializes this transaction. Stage the machine and both stores
    // together. Reject a stale or mismatched snapshot without a partial debit.
    // Pumping stays on the closed fixture until a powered receipt exists.
    bool Advance(Store& A, Store& B, Machine& M, uint64& Clock) const
    {
        if (Clock!=ExpectedStep || Clock==MAX_uint64 || &A==&B ||
            !M.Valid() || M.Parts<3 || M.Mode==ReturnPump || M.Wind || M.Debt!=0. ||
            A.FloorM!=M.Tanks.UpperBaseM || B.FloorM!=M.Tanks.LowerBaseM ||
            double(A.VolumeUL)/1.e9!=M.Tanks.UpperM3 || double(B.VolumeUL)/1.e9!=M.Tanks.LowerM3) return false;
        Store NextA=A,NextB=B;
        const auto Transfer=Admit(NextA,NextB,M.Gate*.25,M.Step);
        if (!Transfer) return false;
        Machine Next=M;
        Next.Tanks.UpperM3=double(NextA.VolumeUL)/1.e9;
        Next.Tanks.LowerM3=double(NextB.VolumeUL)/1.e9;
        Next.Drive(M.Step,-1.,*Transfer);
        if (!Next.Valid()) return false;
        M=Next;
        A=NextA;
        B=NextB;
        ++Clock; // even a valid zero-flow receipt may coast the flywheel
        return true;
    }
};
}

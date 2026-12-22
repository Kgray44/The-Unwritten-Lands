#pragma once

#include "PackGraph.h"
#include <cmath>
#include <span>

namespace Quartermaster
{
// Body X forward, Y starboard, Z up. These are inputs/readouts for the
// Driftwood owner, never a trim, freeboard or stability solver.
using BodyVector=std::array<double,3>;
struct BodyMass
{
    double Kg=0;
    BodyVector CenterM{},DiagonalKgM2{}; // Already oriented in body axes.
};
struct CargoPose
{
    std::uint64_t Item=0,Slot=0;
    Extents CenterMm{}; // signed body-space position, not shape.
    BodyVector DiagonalKgM2{};
};
struct CargoAssessment
{
    bool Valid=false;
    double MassKg=0;
    BodyVector CenterM{},DiagonalKgM2{},CrossKgM2{},MomentNm{};
};
inline bool BodyValid(const BodyMass& B)
{
    if(!std::isfinite(B.Kg)||B.Kg<=0||B.Kg>1e6)return false;
    for(std::size_t I=0;I<3;++I)
        if(!std::isfinite(B.CenterM[I])||std::abs(B.CenterM[I])>1e5||
            !std::isfinite(B.DiagonalKgM2[I])||B.DiagonalKgM2[I]<0||
            B.DiagonalKgM2[I]>1e12)return false;
    return true;
}
inline CargoAssessment AssessCargo(const PackGraph& G,std::uint64_t Carrier,const BodyMass& Base,
    std::span<const CargoPose> Poses)
{
    const auto E=EvaluateGraph(G);
    if(E.Status!=PackResult::Ready||FindPack(G,Carrier)==MaxPackNodes||
        !G.Nodes[FindPack(G,Carrier)].Container||!BodyValid(Base)||Poses.size()>MaxPackNodes)return {};
    std::size_t Expected=0;
    for(std::size_t I=0;I<G.Count;++I)if(G.Nodes[I].Parent==Carrier)++Expected;
    if(Expected!=Poses.size())return {};
    std::array<BodyMass,MaxPackNodes+1> Parts{};
    Parts[0]=Base;
    for(std::size_t I=0;I<Poses.size();++I) {
        const auto& P=Poses[I];const auto K=FindPack(G,P.Item);
        if(!P.Slot||K==MaxPackNodes||G.Nodes[K].Parent!=Carrier)return {};
        for(std::size_t J=0;J<I;++J)if(Poses[J].Item==P.Item||Poses[J].Slot==P.Slot)return {};
        BodyMass M{static_cast<double>(E.Gross[K])/1000.,
            {P.CenterMm[0]/1000.,P.CenterMm[1]/1000.,P.CenterMm[2]/1000.},P.DiagonalKgM2};
        if(!BodyValid(M))return {};
        Parts[I+1]=M;
    }
    CargoAssessment R;R.Valid=true;
    for(std::size_t I=0;I<=Poses.size();++I) {
        const auto& P=Parts[I];R.MassKg+=P.Kg;
        for(std::size_t K=0;K<3;++K)R.CenterM[K]+=P.Kg*P.CenterM[K];
    }
    constexpr double Gravity=9.81;
    R.MomentNm={-Gravity*R.CenterM[1],Gravity*R.CenterM[0],0.}; // About supplied body origin.
    for(auto& V:R.CenterM)V/=R.MassKg;
    for(std::size_t I=0;I<=Poses.size();++I) {
        const auto& P=Parts[I];BodyVector D{};
        for(std::size_t K=0;K<3;++K)D[K]=P.CenterM[K]-R.CenterM[K];
        R.DiagonalKgM2[0]+=P.DiagonalKgM2[0]+P.Kg*(D[1]*D[1]+D[2]*D[2]);
        R.DiagonalKgM2[1]+=P.DiagonalKgM2[1]+P.Kg*(D[0]*D[0]+D[2]*D[2]);
        R.DiagonalKgM2[2]+=P.DiagonalKgM2[2]+P.Kg*(D[0]*D[0]+D[1]*D[1]);
        // Off-diagonal terms xy, xz, yz. The supplied local products are
        // assumed zero; arbitrary rotated cargo needs the owner's full tensor.
        R.CrossKgM2[0]-=P.Kg*D[0]*D[1];
        R.CrossKgM2[1]-=P.Kg*D[0]*D[2];
        R.CrossKgM2[2]-=P.Kg*D[1]*D[2];
    }
    return R;
}
struct CargoPlacement
{
    std::uint64_t Item=0,Slot=0;
    Extents CenterMm{};
    // Owner-qualified, stationary departure candidate; cannot be inferred
    // from mass arithmetic alone (seats, paddles, freeboard, attachment etc.).
    bool HostQualified=false;
};
enum class BalanceResult : std::uint8_t { Proposed,NoImprovement,Stale,Denied,Invalid };
struct BalanceProposal
{
    BalanceResult Status=BalanceResult::Invalid;
    CargoPose Pose{};
    CargoAssessment Before{},After{};
};
inline BalanceProposal BalanceCargo(const PackGraph& G,std::uint64_t Carrier,const BodyMass& Base,
    std::span<const CargoPose> Poses,std::span<const CargoPlacement> Options,std::uint64_t World,
    std::uint64_t Revision,bool StationaryAndAuthorized)
{
    if(World!=G.World||Revision!=G.Revision)return {BalanceResult::Stale};
    if(!StationaryAndAuthorized)return {BalanceResult::Denied};
    const auto Before=AssessCargo(G,Carrier,Base,Poses);
    if(!Before.Valid||Options.size()>256)return {};
    BalanceProposal Best{BalanceResult::NoImprovement,{},Before,Before};
    const auto Score=[](const CargoAssessment& A){
        return A.CenterM[0]*A.CenterM[0]+A.CenterM[1]*A.CenterM[1];
    };
    for(const auto& O:Options) {
        if(!O.HostQualified||!O.Slot)continue;
        std::array<CargoPose,MaxPackNodes> Try{};
        for(std::size_t I=0;I<Poses.size();++I)Try[I]=Poses[I];
        const auto K=FindPack(G,O.Item);
        if(K==MaxPackNodes||G.Nodes[K].Pinned)continue;
        for(std::size_t I=0;I<Poses.size();++I)if(Try[I].Item==O.Item) {
            Try[I].Slot=O.Slot;Try[I].CenterMm=O.CenterMm;
            const auto After=AssessCargo(G,Carrier,Base,{Try.data(),Poses.size()});
            if(!After.Valid)break;
            const auto A=Score(After), B=Score(Best.After);
            const bool Better=A<B-1e-12 || (std::abs(A-B)<=1e-12 &&
                After.CenterM[2]<Best.After.CenterM[2]-1e-12);
            const bool StableTie=Best.Status==BalanceResult::Proposed && std::abs(A-B)<=1e-12 &&
                std::abs(After.CenterM[2]-Best.After.CenterM[2])<=1e-12 &&
                (O.Item<Best.Pose.Item || (O.Item==Best.Pose.Item && O.Slot<Best.Pose.Slot));
            if(Better||StableTie)Best={BalanceResult::Proposed,Try[I],Before,After};
            break;
        }
    }
    return Best;
}
}

#pragma once
#include "../Engineering/Transmission.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
namespace Artisan
{
struct RadialPoint {std::int32_t AtMm=0,RadiusMm=0;};
struct RadialPattern
{
    std::uint64_t Id=0,Revision=0;
    std::size_t Count=0;
    std::array<RadialPoint,32> Points{};
};
struct CopyFit {bool Valid=false;double BlankMm3=0,CopyMm3=0,RemovedMm3=0;};
inline CopyFit FitCopy(const RadialPattern& Master,const RadialPattern& Blank,std::int32_t ToolRadiusMm,std::int32_t RegistrationErrorMm)
{
    if(!Master.Id||!Master.Revision||!Blank.Id||!Blank.Revision||Master.Id==Blank.Id||Master.Count!=Blank.Count||
        Master.Count<2||Master.Count>Master.Points.size()||ToolRadiusMm<=0||ToolRadiusMm>20||
        RegistrationErrorMm<0||RegistrationErrorMm>50)return {};
    CopyFit F;constexpr double Pi=3.14159265358979323846;
    for(std::size_t I=0;I<Master.Count;++I){
        const auto M=Master.Points[I],B=Blank.Points[I];
        if(M.AtMm!=B.AtMm||M.AtMm<0||M.AtMm>2000||M.RadiusMm<3||M.RadiusMm>200||
           B.RadiusMm< M.RadiusMm+RegistrationErrorMm||B.RadiusMm>300||(!I&&M.AtMm!=0))return {};
        if(I){
            const auto N=Master.Points[I-1],A=Blank.Points[I-1];
            const auto L=M.AtMm-N.AtMm;
            if(L<2*ToolRadiusMm||std::abs(M.RadiusMm-N.RadiusMm)>L)return {}; // conservative tool access
            const auto Cone=[&](double x,double y){return Pi*L*(x*x+x*y+y*y)/3.;};
            F.CopyMm3+=Cone(M.RadiusMm,N.RadiusMm);
            F.BlankMm3+=Cone(B.RadiusMm,A.RadiusMm);
        }
    }
    F.RemovedMm3=F.BlankMm3-F.CopyMm3;F.Valid=F.RemovedMm3>0;return F;
}
// Geometry is pinned by the host's master/blank records. Each work grant is
// from the existing transmission owner and must be debited in the same
// durable QM job update; no wall-clock catch-up or fabricated torque.
struct WorkGrant
{
    std::uint64_t World=0,Job=0,Sequence=0,Master=0,MasterRevision=0;
    std::int64_t AllocatedJ=0;
    Ingenuity::TransmissionWork Receipt{};
    bool operator==(const WorkGrant& B)const{
        return World==B.World&&Job==B.Job&&Sequence==B.Sequence&&Master==B.Master&&MasterRevision==B.MasterRevision&&
            AllocatedJ==B.AllocatedJ&&Receipt.Valid==B.Receipt.Valid&&Receipt.InputNm==B.Receipt.InputNm&&
            Receipt.InputJ==B.Receipt.InputJ&&Receipt.UsefulJ==B.Receipt.UsefulJ&&Receipt.LossJ==B.Receipt.LossJ;
    }
};
struct BatchJob
{
    std::uint64_t World=0,Id=0,Master=0,MasterRevision=0;
    std::int32_t Count=0,Done=0;
    std::uint64_t LastSequence=0;
    std::int64_t ProgressJ=0;
    bool Active=false;
    std::int64_t RequiredJ=0;
    WorkGrant Last{};
};
struct MachineAccess {bool Authorized=false,MasterPresent=false,BlankReserved=false,ClampConfirmed=false,OutputSpace=false,MotionConfirmed=false;};
enum class JobStatus : std::uint8_t {Advanced,CompletedUnit,Replay,Conflict,Blocked,Invalid,Finished};
struct JobProposal {JobStatus Status=JobStatus::Invalid;BatchJob Job{};};
inline bool ValidGrant(const WorkGrant& G){
    const auto& W=G.Receipt;const auto E=[](double X){return std::isfinite(X)&&X>=0&&X<=1.e9;};
    return G.World&&G.Job&&G.Sequence&&G.Master&&G.MasterRevision&&G.AllocatedJ>0&&G.AllocatedJ<=1000000000&&
        W.Valid&&E(W.InputJ)&&E(W.UsefulJ)&&E(W.LossJ)&&E(W.InputNm)&&G.AllocatedJ<=W.UsefulJ&&
        std::abs(W.InputJ-W.UsefulJ-W.LossJ)<=std::max(1.,W.InputJ)*1.e-8;
}
inline bool ValidBatchJob(const BatchJob& J){
    if(!J.World||!J.Id||!J.Master||!J.MasterRevision||J.Count<1||J.Count>64||J.Done<0||J.Done>J.Count||
       J.RequiredJ<=0||J.RequiredJ>1000000000||J.ProgressJ<0||J.ProgressJ>=J.RequiredJ||
       J.Active!=(J.ProgressJ>0)||(J.Done==J.Count&&J.Active)||J.Last.Sequence!=J.LastSequence)return false;
    if(!J.LastSequence)return J.Last==WorkGrant{}&&!J.Active&&!J.Done;
    if(!ValidGrant(J.Last)||J.Last.World!=J.World||J.Last.Job!=J.Id||J.Last.Master!=J.Master||
        J.Last.MasterRevision!=J.MasterRevision||J.Last.AllocatedJ>J.RequiredJ)return false;
    return J.Active?J.ProgressJ>=J.Last.AllocatedJ:J.Done>0;
}
inline JobProposal AdvanceBatch(const BatchJob& J,const WorkGrant& G,MachineAccess A)
{
    const auto Refuse=[&](JobStatus S){return JobProposal{S,J};};
    if(!ValidBatchJob(J)||!ValidGrant(G)||G.World!=J.World||G.Job!=J.Id||G.Master!=J.Master||
       G.MasterRevision!=J.MasterRevision)return Refuse(JobStatus::Invalid);
    if(!A.Authorized)return Refuse(JobStatus::Blocked);
    if(G.Sequence==J.LastSequence)return Refuse(G==J.Last?JobStatus::Replay:JobStatus::Conflict);
    if(G.Sequence<J.LastSequence)return Refuse(JobStatus::Conflict);
    if(J.Done==J.Count)return Refuse(JobStatus::Finished);
    if(!A.MasterPresent||!A.BlankReserved||!A.ClampConfirmed||!A.OutputSpace||!A.MotionConfirmed)return Refuse(JobStatus::Blocked);
    // The work owner must bound this allocation before granting it. Do not
    // spill leftover energy into a second unqualified piece or debit twice.
    if(G.AllocatedJ>J.RequiredJ-J.ProgressJ)return Refuse(JobStatus::Invalid);
    auto N=J;N.ProgressJ+=G.AllocatedJ;N.Active=true;N.LastSequence=G.Sequence;N.Last=G;
    if(N.ProgressJ==N.RequiredJ){++N.Done;N.ProgressJ=0;N.Active=false;return {JobStatus::CompletedUnit,N};}
    return {JobStatus::Advanced,N};
}
enum class DrumPhase : std::uint8_t {Feed,Clamp,Cut,RetractRelease};
enum class DrumAction : std::uint8_t {Hold,Feed,Clamp,Engage,Release};
struct Feedback {bool DriveReady=false,BlankSeated=false,ClampClosed=false,CutterHome=false,OutputReady=false;};
inline DrumAction DrumRequest(DrumPhase P,Feedback F)
{
    if(!F.DriveReady||!F.OutputReady)return DrumAction::Hold;
    switch(P){
        case DrumPhase::Feed:return F.CutterHome&&!F.ClampClosed&&!F.BlankSeated?DrumAction::Feed:DrumAction::Hold;
        case DrumPhase::Clamp:return F.CutterHome&&F.BlankSeated&&!F.ClampClosed?DrumAction::Clamp:DrumAction::Hold;
        case DrumPhase::Cut:return F.BlankSeated&&F.ClampClosed?DrumAction::Engage:DrumAction::Hold;
        case DrumPhase::RetractRelease:return F.CutterHome&&F.ClampClosed?DrumAction::Release:DrumAction::Hold;
    }return DrumAction::Hold;
}
}

#pragma once
#include "FlightState.h"
namespace Kestrel
{
// Movement supplies the currently authorized world/rig/frame and real
// clearance. The proposal never changes the pawn or applies gravity. Native
// CharacterMovement consumes it once in its accepted physics step.
struct FrameInput
{
    std::uint64_t World=0,RigId=0,RigRevision=0,Frame=0,WeatherRevision=0;
    double Seconds=0,Delta=0;
    Vec VelocityCmS{},WindMs{};
    double Density=0;
    Access Allowed{};
    Controls Input{};
};
struct MovementState
{
    Session Equipment{};
    Attitude Wing{};
    std::uint64_t LastFrame=0;
    double NextSeconds=0,RecoveryRemaining=0;
};
struct MovementProposal
{
    bool Valid=false;
    MovementState Next{};
    Vec AccelerationCmS2{};
    ForceSample Forces{};
};
inline MovementProposal ProposeMovement(const Rig& R,const MovementState& S,const FrameInput& F)
{
    if(!ValidSession(S.Equipment)||!ValidAttitude(S.Wing)||!ValidRig(R)||!F.Frame||F.Frame<=S.LastFrame||
       F.World!=S.Equipment.World||F.RigId!=S.Equipment.RigId||F.RigRevision!=S.Equipment.RigRevision||
       !F.WeatherRevision||!std::isfinite(F.Seconds)||F.Seconds<0||!std::isfinite(F.Delta)||F.Delta<=0||F.Delta>.25||
       (S.LastFrame&&std::abs(F.Seconds-S.NextSeconds)>1e-5)||!F.VelocityCmS.Finite(20000)||!F.WindMs.Finite(100))return {};
    auto N=S;
    if(!StepDeployment(N.Equipment,R,F.Delta,F.Allowed))return {};
    const auto V=F.VelocityCmS*.01;
    auto Input=F.Input;
    N.RecoveryRemaining=Input.RecoverStall?StallRecoveryMemory(R,N.Wing,V-F.WindMs,F.Density,S.RecoveryRemaining,F.Delta):0.;
    Input.RecoveryAssist=N.RecoveryRemaining;
    N.Wing=Control(R,N.Wing,V,F.WindMs,Input,F.Delta,F.Density);
    const auto Aero=Forces(R,V,F.WindMs,F.Density,N.Wing,N.Equipment.Open,F.Input.FlapDrag);
    if(!Aero.Valid)return {};
    N.LastFrame=F.Frame;N.NextSeconds=F.Seconds+F.Delta;
    return {true,N,Aero.Acceleration*100.,Aero};
}
struct Presentation
{
    bool Valid=false;
    double SpanM=0,HingeRad=0,CanvasLoad=0,HarnessLoadN=0,Flutter=0,WindIntensity=0;
};
inline Presentation Present(const MovementState& S,const Rig& R,const ForceSample& F)
{
    if(!ValidSession(S.Equipment)||!ValidRig(R)||!F.Valid||!std::isfinite(F.LiftN)||!std::isfinite(F.DragN))return {};
    const auto O=Smooth01(S.Equipment.Open);
    return {true,.45+(R.SpanM-.45)*O,O*Pi/2,
        std::clamp(F.LoadFactor/2.,0.,1.),F.Total.Length(),F.Stalled?O:0.,std::clamp(F.SpeedMs/30.,0.,1.)};
}
// Conservative rotational sweep radius for the owner, not a clearance query.
// Covers both tips across the entire larger pre/post deployment envelope.
inline double SweepRadiusM(const Rig& R,double Before,double After)
{
    if(!ValidRig(R)||!std::isfinite(Before)||!std::isfinite(After)||Before<0||Before>1||After<0||After>1)return 0;
    const auto Span=.45+(R.SpanM-.45)*Smooth01(std::max(Before,After));
    return std::hypot(Span*.5,R.AreaM2/R.SpanM)+.35;
}
struct RecoveryRecord
{
    bool Valid=false;
    std::uint64_t World=0,Rig=0,Revision=0,SafeSupport=0,LastIntent=0;
};
inline RecoveryRecord MakeRecovery(const MovementState& S,std::uint64_t SafeSupport,bool HostConfirmed)
{
    if(!HostConfirmed||!SafeSupport||!ValidSession(S.Equipment))return {};
    const auto& K=S.Equipment;
    return {true,K.World,K.RigId,K.RigRevision,SafeSupport,K.Last.Sequence};
}
struct RecoveryResult{bool Valid=false;Session Equipment{};std::uint64_t MinimumNewIntent=0,SafeSupport=0;};
// Midflight save policy restores a folded rig only on an existing validated
// support and rejects stale intent separately at the host boundary. No
// rig grant or teleport here. Legacy absence is handled by Core untouched.
inline RecoveryResult RestoreFolded(const RecoveryRecord& R,std::uint64_t World,bool SupportCurrent)
{
    if(!R.Valid||!R.World||R.World!=World||!SupportCurrent||!R.SafeSupport||!R.Rig||!R.Revision||
        R.LastIntent==UINT64_MAX)return {};
    return {true,Equipped(R.World,R.Rig,R.Revision),R.LastIntent+1,R.SafeSupport};
}
}

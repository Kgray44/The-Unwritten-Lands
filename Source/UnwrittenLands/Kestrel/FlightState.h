#pragma once
#include "Aero.h"
namespace Kestrel
{
enum class Phase : std::uint8_t {Unequipped,Folded,Opening,Loaded,Folding};
enum class Command : std::uint8_t {Deploy,Fold};
enum class IntentResult : std::uint8_t {Applied,Replay,ReplayDenied,Denied,Blocked,Conflict,Stale,Invalid};
struct Access
{
    bool Authorized=false,Equipped=false,Airborne=false,Clear=false,Enabled=false,LineActive=false;
};
struct Intent
{
    std::uint64_t World=0,RigId=0,RigRevision=0,Sequence=0;
    Command Action=Command::Deploy;
    bool operator==(const Intent&)const=default;
};
struct Session
{
    std::uint64_t World=0,RigId=0,RigRevision=0;
    Phase Mode=Phase::Unequipped;
    double Open=0;
    Intent Last{};
    IntentResult LastResult=IntentResult::Invalid;
};
inline Session Equipped(std::uint64_t World,std::uint64_t RigId,std::uint64_t Revision)
{
    if(!World||!RigId||!Revision)return {};
    return {World,RigId,Revision,Phase::Folded};
}
inline bool ValidSession(const Session& S)
{
    if(!S.World||!S.RigId||!S.RigRevision||!std::isfinite(S.Open)||S.Open<0||S.Open>1||
        static_cast<unsigned>(S.Mode)>static_cast<unsigned>(Phase::Folding))return false;
    if((S.Mode==Phase::Folded||S.Mode==Phase::Unequipped)&&S.Open!=0)return false;
    if(S.Mode==Phase::Loaded&&S.Open!=1)return false;
    return (!S.Last.Sequence&&S.Last==Intent{}&&S.LastResult==IntentResult::Invalid)||(S.Last.Sequence&&static_cast<unsigned>(S.Last.Action)<=static_cast<unsigned>(Command::Fold)&&S.Last.World==S.World&&S.Last.RigId==S.RigId&&S.Last.RigRevision==S.RigRevision&&
        (S.LastResult==IntentResult::Applied||S.LastResult==IntentResult::Blocked));
}
inline IntentResult Apply(Session& S,const Intent& I,Access A)
{
    if(!ValidSession(S)||!I.Sequence||static_cast<unsigned>(I.Action)>static_cast<unsigned>(Command::Fold))return IntentResult::Invalid;
    if(!A.Authorized||!A.Equipped||I.World!=S.World||I.RigId!=S.RigId||I.RigRevision!=S.RigRevision)return IntentResult::Denied;
    if(I.Sequence<S.Last.Sequence)return IntentResult::Stale;
    if(I.Sequence==S.Last.Sequence){
        if(I!=S.Last)return IntentResult::Conflict;
        return S.LastResult==IntentResult::Applied?IntentResult::Replay:IntentResult::ReplayDenied;
    }
    S.Last=I;S.LastResult=IntentResult::Blocked;
    if(I.Action==Command::Deploy){
        if(!A.Airborne||!A.Clear||!A.Enabled||A.LineActive||S.Mode!=Phase::Folded)return S.LastResult;
        S.Mode=Phase::Opening;S.Open=0;
    } else {
        if(S.Mode!=Phase::Opening&&S.Mode!=Phase::Loaded)return S.LastResult;
        S.Mode=Phase::Folding;
    }
    return S.LastResult=IntentResult::Applied;
}
// This state machine never writes position, velocity, movement mode, line,
// inventory or force. Host supplies the swept physical clearance each step.
inline bool StepDeployment(Session& S,const Rig& R,double Dt,Access A)
{
    if(!ValidSession(S)||!ValidRig(R)||!std::isfinite(Dt)||Dt<=0||Dt>.25)return false;
    if(!A.Equipped){S.Mode=Phase::Unequipped;S.Open=0;return true;}
    if(!A.Authorized||!A.Airborne||!A.Clear||!A.Enabled||A.LineActive){
        S.Mode=Phase::Folded;S.Open=0;return true;
    }
    if(S.Mode==Phase::Opening){
        S.Open=std::min(1.,S.Open+Dt/R.OpenSeconds);
        if(S.Open==1.)S.Mode=Phase::Loaded;
    } else if(S.Mode==Phase::Folding){
        S.Open=std::max(0.,S.Open-Dt/(R.FoldSeconds>0?R.FoldSeconds:.6*R.OpenSeconds));
        if(S.Open==0.)S.Mode=Phase::Folded;
    }
    return true;
}
struct Controls{double Pitch=0,Bank=0,Assist=1,FlapDrag=0,YawFollow=1;bool HoldPitch=false,GroundCourseYaw=false;};
inline double Wrap(double a){return std::remainder(a,2*Pi);}
inline double Toward(double From,double To,double Step){return From+std::clamp(To-From,-Step,Step);}
inline Attitude Control(const Rig& R,Attitude A,Vec Ground,Vec Wind,Controls Input,double Dt)
{
    if(!ValidRig(R)||!ValidAttitude(A)||!Ground.Finite(200)||!Wind.Finite(100)||
        !std::isfinite(Input.Pitch)||!std::isfinite(Input.Bank)||!std::isfinite(Input.Assist)||!std::isfinite(Input.YawFollow)||Input.YawFollow<0||Input.YawFollow>1||
        std::abs(Input.Pitch)>1||std::abs(Input.Bank)>1||Input.Assist<0||Input.Assist>1||
        !std::isfinite(Dt)||Dt<=0||Dt>.25)return A;
    const auto U=Ground-Wind;const auto Speed=U.Length();
    const auto Horizontal=std::hypot(U.x,U.y);
    const double Authority=.15+.85*Smooth01(Speed/10.);
    const double Path=std::atan2(U.z,std::max(.001,Horizontal));
    const auto Trim=std::clamp(Path+.14+Input.Pitch*.32,-1.15,.85);
    const double TargetPitch=Input.Assist*Trim+(1-Input.Assist)*std::clamp(A.Pitch+Input.Pitch*.4,-1.15,.85);
    if(!Input.HoldPitch)A.Pitch=Toward(A.Pitch,TargetPitch,.95*Authority*Dt);
    A.Bank=Toward(A.Bank,Input.Bank*.75,1.25*Authority*R.RollResponse*Dt);
    const auto YawVector=Input.GroundCourseYaw?Ground:U;
    if(std::hypot(YawVector.x,YawVector.y)>.05){
        const auto PathYaw=std::atan2(YawVector.y,YawVector.x);
        A.Yaw=Wrap(A.Yaw+std::clamp(Wrap(PathYaw-A.Yaw),-.85*Authority*Dt*Input.YawFollow,.85*Authority*Dt*Input.YawFollow));
    }
    return A;
}
}

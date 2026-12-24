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
struct Controls{double Pitch=0,Bank=0,Assist=1,FlapDrag=0,YawFollow=1;bool HoldPitch=false,GroundCourseYaw=false,RecoverStall=false;double RecoveryAssist=0.;bool ApproachFlare=false;};
inline double Wrap(double a){return std::remainder(a,2*Pi);}
inline double Toward(double From,double To,double Step){return From+std::clamp(To-From,-Step,Step);}
inline double StallRecoveryMemory(const Rig& R,Attitude A,Vec U,double density,double previous,double dt)
{
    if(!ValidRig(R)||!ValidAttitude(A)||!U.Finite(200)||!std::isfinite(density)||density<.3||density>1.6||!std::isfinite(previous)||!std::isfinite(dt)||dt<=0||dt>.25)return 0.;
    const double speed=U.Length();if(speed<2.)return std::max(0.,previous-dt);
    const auto b=Basis(A);const auto dir=U*(1./speed);const double forward=dir.Dot(b.Chord);
    const double alpha=std::atan2(-dir.Dot(b.Normal),forward);
    double maxCL=0.;for(std::size_t i=0;i<R.Curve.Count;++i)maxCL=std::max(maxCL,R.Curve.Points[i].CL);
    const double stall=std::sqrt(2.*R.MassKg*Gravity/(density*R.AreaM2*std::max(.1,maxCL)));
    const double BankStall=stall/std::sqrt(std::max(.50,std::cos(A.Bank)));
    const bool endangered=std::abs(alpha)>.30||forward<.42||(std::abs(A.Bank)>.30&&speed<1.05*BankStall)||(previous>0.&&U.z<-2.5&&speed>1.05*stall)||(U.z<-4.&&A.Pitch<-.35)||(U.z>3.&&A.Pitch>.30);
    // Dwell through the energy recovery, rather than freeze the first
    // nose-down attitude the instant the angle comes inside the stall band.
    return endangered?3.5:std::max(0.,previous-dt);
}
inline Attitude Control(const Rig& R,Attitude A,Vec Ground,Vec Wind,Controls Input,double Dt,double Density=1.2)
{
    if(!ValidRig(R)||!ValidAttitude(A)||!Ground.Finite(200)||!Wind.Finite(100)||
        !std::isfinite(Input.RecoveryAssist)||Input.RecoveryAssist<0||!std::isfinite(Input.Pitch)||!std::isfinite(Input.Bank)||!std::isfinite(Input.Assist)||!std::isfinite(Input.YawFollow)||Input.YawFollow<0||Input.YawFollow>1||
        std::abs(Input.Pitch)>1||std::abs(Input.Bank)>1||Input.Assist<0||Input.Assist>1||
        !std::isfinite(Dt)||Dt<=0||Dt>.25||!std::isfinite(Density)||Density<.3||Density>1.6)return A;
    const Attitude Prior=A;const auto U=Ground-Wind;const auto Speed=U.Length();
    const auto Horizontal=std::hypot(U.x,U.y);
    const double Authority=.15+.85*Smooth01(Speed/10.);
    const double Path=std::atan2(U.z,std::max(.001,Horizontal));
    const auto Trim=std::clamp(Path+.14+Input.Pitch*.32,-1.15,.85);
    const double TargetPitch=Input.Assist*Trim+(1-Input.Assist)*std::clamp(A.Pitch+Input.Pitch*.4,-1.15,.85);
    // Ordinary angle-hold must not freeze a wing in an unrecoverable stall
    // as the relative air vector changes. Preserve the pilot trim and use
    // only bounded attitude movement, never fabricated lift or velocity.
    const auto B=Basis(A);
    const auto Direction=Speed>1.e-5?U*(1./Speed):Vec{};
    const double Forward=Direction.Dot(B.Chord);
    const double Alpha=std::atan2(-Direction.Dot(B.Normal),Forward);
    double MaxCL=0.;for(std::size_t i=0;i<R.Curve.Count;++i)MaxCL=std::max(MaxCL,R.Curve.Points[i].CL);
    const double StallSpeed=std::sqrt(2.*R.MassKg*Gravity/(std::clamp(Density,.3,1.6)*R.AreaM2*std::max(.1,MaxCL)));
    const double RequestedBank=Input.Bank*.75;
    const double BankStall=StallSpeed/std::sqrt(std::max(.50,std::cos(std::max(std::abs(A.Bank),std::abs(RequestedBank)))));
    const double Slow=Input.RecoverStall&&Speed>2.?Smooth01((1.05*BankStall-Speed)/(.30*BankStall))*Smooth01(std::max(std::abs(A.Bank),std::abs(RequestedBank))/.45):0.;
    const double Recovery=Input.RecoverStall&&Speed>2.?
        std::max({Smooth01((std::abs(Alpha)-.28)/.32),Smooth01((.50-Forward)/.50),Slow,Smooth01(Input.RecoveryAssist)}):0.;
    const bool DeliberateDive=Input.RecoverStall&&!Input.HoldPitch&&Input.Pitch<-.36&&Forward>.25&&std::abs(Alpha)<R.Curve.StallRad;
    if(!Input.HoldPitch||Recovery>0.){
        const double SafeTrim=std::clamp(Path+.14+std::clamp(Input.Pitch,-.28,.12)*.32+.05*Slow,-1.43,.85);
        const double PitchGoal=TargetPitch+(SafeTrim-TargetPitch)*(DeliberateDive?0.:Recovery);
        A.Pitch=Toward(A.Pitch,PitchGoal,(.95+.85*Recovery)*Authority*Dt);
    }
    // Available vertical lift falls as bank grows; smoothly reduce excessive
    // bank demand only when actual airspeed cannot support its load factor.
    const double LiftBudget=.5*Density*Speed*Speed*R.AreaM2*MaxCL*.92;
    const double BankLimit=Input.RecoverStall&&Speed>2.?
        std::min(.75,std::acos(std::clamp(R.MassKg*Gravity/std::max(1.,LiftBudget),0.,1.))):.75;
    A.Bank=Toward(A.Bank,std::clamp(RequestedBank,-BankLimit,BankLimit)*(1.-.25*Slow),1.25*Authority*R.RollResponse*Dt);
    const auto YawVector=Input.GroundCourseYaw?Ground:U;
    if(std::hypot(YawVector.x,YawVector.y)>.05){
        double PathYaw=std::atan2(YawVector.y,YawVector.x);
        // Track ground course normally. A nearly crosswise/reverse relative
        // airflow cannot be flown with ground-course tracking alone. Bound
        // the crab angle while preserving launch-heading grace and smoothness.
        if(Input.RecoverStall&&Input.GroundCourseYaw&&Horizontal>.55){
            const double AirYaw=std::atan2(U.y,U.x);
            const double Crab=Wrap(PathYaw-AirYaw);
            const double Limit=.85-.50*Recovery;
            PathYaw=Wrap(AirYaw+std::clamp(Crab,-Limit,Limit));
        }
        const double HeadingError=Wrap(PathYaw-A.Yaw);
        // Calm high-energy recovery may change course faster than ordinary
        // flight. Smoothly increase bounded tracking far from the actual
        // course; fade the extra rate near alignment. Launch grace still
        // multiplies the entire correction, and no velocity is overwritten.
        const double CourseCatchup=Input.RecoverStall&&Input.GroundCourseYaw?
            .8*Smooth01(std::abs(HeadingError)/.12):0.;
        const double Rate=(.85+.65*Recovery+CourseCatchup)*Authority*Dt*Input.YawFollow;
        A.Yaw=Wrap(A.Yaw+std::clamp(HeadingError,-Rate,Rate));
    }
    // Keep power/energy conversion believable: a turn must not balloon
    // to >2g then stall from lost forward kinetic energy. This limits
    // commanded incidence using the actual q and curve, not applied force.
    // Explicit landing flare retains its separate verified load envelope.
    if(Input.RecoverStall&&!Input.ApproachFlare&&Speed>4.){
        const auto NewBasis=Basis(A);
        const double NewForward=Direction.Dot(NewBasis.Chord);
        const double ActualAlpha=std::atan2(-Direction.Dot(NewBasis.Normal),NewForward);
        const double Q=.5*Density*Speed*Speed*R.AreaM2;
        const double VerticalProjection=std::max(.65,std::cos(A.Bank)*std::cos(Path));
                // Explicit pilot raise at useful kinetic energy is not the same
        // as an uncommanded bank balloon. Allow a bounded swoop, tapering
        // its load request as airspeed approaches the bank-dependent stall.
        const double Pull=Smooth01(std::max(0.,Input.Pitch)/.28)*Smooth01((Speed/BankStall-1.12)/.45);
        const double MaxLoad=std::min(1.85,(1.13+.17*Recovery+.48*Pull)/VerticalProjection);
        const double LimitCL=MaxLoad*R.MassKg*Gravity/Q;
        auto AlphaFor=[&](double CL){
            double lo=0.,hi=R.Curve.StallRad;
            for(int i=0;i<20;++i){const double m=(lo+hi)*.5;if(Evaluate(R.Curve,m).CL<=CL)lo=m;else hi=m;}
            return lo;
        };
        const double Upper=AlphaFor(LimitCL);
        double Desired=std::min(ActualAlpha,Upper);
        if(!DeliberateDive&&Recovery>.15&&U.z<-3.5&&Speed>StallSpeed*1.12&&NewForward>.35){
            const double PulloutCL=std::min(LimitCL,(1.20+.10*Recovery)*R.MassKg*Gravity/(Q*VerticalProjection));
            Desired=std::max(Desired,AlphaFor(PulloutCL));
        }
        if(Pull>.01&&NewForward>.35){
            const double SwoopCL=std::min(LimitCL,(1.10+.65*Pull)*R.MassKg*Gravity/(Q*VerticalProjection));
            Desired=std::max(Desired,AlphaFor(SwoopCL));
        }
        if(NewForward>.25&&std::abs(Desired-ActualAlpha)>.0001){
            const double Goal=std::clamp(A.Pitch+Desired-ActualAlpha,-1.43,.85);
            A.Pitch=Toward(Prior.Pitch,Goal,1.65*Authority*Dt);
        }
    }
    return A;
}
}

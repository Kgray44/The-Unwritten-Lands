#pragma once
#include "Aero.h"
#include "../Engineering/Transmission.h"
#include "../Engineering/LineDrive.h"
namespace Kestrel
{
struct TowEnvelope{bool Valid=false,SpeedReady=false;double LineSpeedMs=0,ForceN=0;Ingenuity::TransmissionWork Work{};};
// Steady drive fixture explicitly using the existing transmission. No
// synthetic line forces are applied to the player; shared LineV1 owns them.
inline TowEnvelope EvaluateTowDrive(const Ingenuity::Transmission& T,unsigned Drum,double TorqueNm,
    double SpeedRadS,double RadiusM,double RequiredPullN,double DesiredSpeedMs,double Seconds,double AvailableJ)
{
    const auto In=[](double x,double l,double h){return std::isfinite(x)&&x>=l&&x<=h;};
    if(!T.Valid()||!T.Connected(Drum)||!In(TorqueNm,.01,1e5)||!In(SpeedRadS,.01,1000)||
       !In(RadiusM,.01,2)||!In(RequiredPullN,1,1e5)||!In(DesiredSpeedMs,.1,100)||
       !In(Seconds,.01,10)||!In(AvailableJ,0,1e9))return {};
    const auto ratio=std::abs(T.Ratio(Drum));
    const auto Target=RequiredPullN*RadiusM;
    const auto NeedTorque=T.ReflectedLoad(Drum,Target);
    const std::array<Ingenuity::ShaftLoad,1> load{{{Drum,Target}}};
    const auto W=T.Work(SpeedRadS*Seconds,std::min(AvailableJ,TorqueNm*SpeedRadS*Seconds),load);
    if(!W.Valid||NeedTorque>TorqueNm)return {};
    const auto V=SpeedRadS*ratio*RadiusM;
    return {true,V>=DesiredSpeedMs,V,RequiredPullN,W};
}
struct TowReadback
{
    Ingenuity::LineV1::Key Identity{};
    std::uint64_t LastStep=0;double LastBodyJ=0;bool Released=false;
    double LastInputJ=0,LastHeatJ=0,LastRotorJ=0;
};
struct TowResult{bool Valid=false,Replay=false;TowReadback State{};double BodyWorkJ=0;};
inline TowResult ObserveTow(const TowReadback& S,const Ingenuity::LineV1::Ledger& B,bool PilotConsent,bool OperatorConsent)
{
    if(!PilotConsent||!OperatorConsent||S.Released||!S.Identity.Line||!S.Identity.Generation||
        B.Tag.Identity!=S.Identity||!B.Tag.Step||!std::isfinite(B.InputJ)||!std::isfinite(B.BodyJ)||
        !std::isfinite(B.HeatJ)||!std::isfinite(B.RotorJ)||B.InputJ<0||B.InputJ>1e12||B.HeatJ<0||B.RotorJ<0||
        std::abs(B.BalanceJ())>1.e-7*std::max(1.,B.InputJ)||B.Tag.Step<S.LastStep||
        B.InputJ<S.LastInputJ||B.HeatJ<S.LastHeatJ)return {};
    if(B.Tag.Step==S.LastStep){
        if(B.BodyJ!=S.LastBodyJ||B.InputJ!=S.LastInputJ||B.HeatJ!=S.LastHeatJ||B.RotorJ!=S.LastRotorJ)return {};
        return {true,true,S,0};
    }
    auto N=S;N.LastStep=B.Tag.Step;N.LastBodyJ=B.BodyJ;N.LastInputJ=B.InputJ;N.LastHeatJ=B.HeatJ;N.LastRotorJ=B.RotorJ;
    return {true,false,N,B.BodyJ-S.LastBodyJ}; // readout only, never motion credit
}
struct ReleaseReadback{bool Valid=false;TowReadback State{};Vec Velocity{};};
inline ReleaseReadback ReleaseTow(const TowReadback& S,const Ingenuity::LineV1::State& Line,Vec ActualVelocity,bool HostResolved)
{
    if(!HostResolved||S.Released||!ActualVelocity.Finite(200)||Line.Current.Tag.Identity!=S.Identity||
       !Line.Current.Tag.Step||Line.Current.Tag.Step<S.LastStep||Line.Mode!=Ingenuity::LineV1::Phase::Released)return {};
    auto N=S;N.Released=true;N.LastStep=Line.Current.Tag.Step;
    return {true,N,ActualVelocity};
}
}

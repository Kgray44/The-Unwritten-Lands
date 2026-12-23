#pragma once
#include "FlightState.h"
namespace Kestrel {
// Read-only field-guide projection; world movement remains the sole authority.
enum class ReadoutMode : std::uint8_t {Hidden,Ground,Ready,Opening,Flying,Folding,GroundArmed};
struct Readout { ReadoutMode Mode=ReadoutMode::Hidden; int Percent=0; double AirspeedMs=0,VerticalMs=0,LiftN=0; bool FlareReady=false,Flaring=false; double FlapDegrees=0; bool VarioValid=false,AirVerticalAvailable=false; double SmoothedClimbMs=0,EnergyClimbMs=0,LocalAirVerticalMs=0; std::uint64_t ThermalId=0; double ThermalContributionMs=0,ThermalRadiusM=0; Vec ThermalCenterM{}; };
inline Readout FlightReadout(bool Armed,const Session& S,double Visible,bool Air,double Speed,double Vertical,double Lift,bool LaunchArmed=false)
{
    if(!Armed||!ValidSession(S)||!std::isfinite(Visible)||Visible<0||Visible>1||S.Mode==Phase::Unequipped)return {};
    if(S.Mode==Phase::Folded){
        if(Visible>0)return {ReadoutMode::Folding,static_cast<int>(std::lround(Visible*100))};
        return {Air?ReadoutMode::Ready:LaunchArmed?ReadoutMode::GroundArmed:ReadoutMode::Ground};
    }
    if(!Air||!std::isfinite(Speed)||!std::isfinite(Vertical)||!std::isfinite(Lift)||Speed<0||Lift<0)return {};
    const auto Mode=S.Mode==Phase::Opening?ReadoutMode::Opening:S.Mode==Phase::Loaded?ReadoutMode::Flying:ReadoutMode::Folding;
    return {Mode,static_cast<int>(std::lround(Visible*100)),Speed,Vertical,Lift};
}
}

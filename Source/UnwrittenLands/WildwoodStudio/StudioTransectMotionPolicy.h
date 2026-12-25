#pragma once
#include <cmath>
namespace WildwoodStudio::TransectMotion
{
// Engine movement callback uses actual simulation time, never screenshot wall time.
// An actual owner endpoint chain is mandatory before any time-aware displacement allowance.
struct Event {double ChainM,ChainZ,TravelM,TravelZ,SimulationSeconds,MaxSpeedMps,MaxStepM;bool TeleportOrCorrection,Grounded;};
inline const char* Reject(const Event& E)
{
    if(!std::isfinite(E.ChainM+E.ChainZ+E.TravelM+E.TravelZ+E.SimulationSeconds+E.MaxSpeedMps+E.MaxStepM)||E.ChainM<0.||E.ChainZ<0.||E.TravelM<0.||E.TravelZ<0.||E.MaxSpeedMps<=0.||E.MaxStepM<0.)return "invalid_owner_event";
    if(E.ChainM>.08||E.ChainZ>.15)return "owner_endpoint_chain_break";
    if(E.TeleportOrCorrection&&(E.TravelM>.08||E.TravelZ>.15))return "owner_teleport_or_penetration_correction";
    if((E.TravelM>.04||E.TravelZ>.10)&&!E.Grounded)return "owner_move_not_grounded";
    if(E.SimulationSeconds<=0.||E.SimulationSeconds>1.)return E.TravelM>.02||E.TravelZ>.05?"unsupported_simulation_interval":nullptr;
    if(E.TravelM>E.MaxSpeedMps*E.SimulationSeconds*1.16+.08)return "owner_displacement_exceeds_actual_simulation";
    if(E.TravelZ>E.TravelM*1.2+E.MaxStepM+.08)return "owner_vertical_discontinuity";
    return nullptr;
}
inline bool Stationary(double M,double Z){return std::isfinite(M+Z)&&M>=0.&&Z>=0.&&M<=.08&&Z<=.12;}
}

#pragma once
#include <cmath>
namespace CompassNative::DisplayPreview
{
// Native caller supplies actual foreground, viewport, monitor and effective
// output observations. This policy never writes a display or fabricates one.
struct Observation { bool Active=false,Owner=false,Focused=false,SameSurface=false,KnownMonitor=false,SameMonitor=false,Applied=false; double Now=0.,Deadline=0.; };
enum class Decision { Wait,KeepAvailable,Revert };
inline Decision Check(const Observation& O)
{
    if(!O.Active||!O.Owner||!O.Focused||!O.SameSurface||!O.KnownMonitor||!O.SameMonitor||!std::isfinite(O.Now)||!std::isfinite(O.Deadline)||(O.Now>=O.Deadline||O.Now<O.Deadline-15.001))return Decision::Revert;
    if(O.Applied)return Decision::KeepAvailable;
    return O.Now>=O.Deadline-11.?Decision::Revert:Decision::Wait;
}
inline bool CanKeep(const Observation& O){return Check(O)==Decision::KeepAvailable;}
}

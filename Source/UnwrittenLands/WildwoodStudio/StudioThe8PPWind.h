#pragma once
#include "StudioVendorPPWind.h"
namespace WildwoodStudio::VendorPP {
// Actual The8 PP2 graph has four independently authored angle amplitudes,
// and two orthogonal direction axes. Phase-speed parameters are intentionally
// not part of this result: the graph multiplies them by Time.
struct The8Slot {
    bool Authenticated=false,PPEnabled=false;
    unsigned ActiveMask=0;
    double Authored[4]={0,0,0,0};
};
struct The8Frame {
    bool Valid=false,Write=false;
    unsigned ActiveMask=0;
    double X[2]={1,0},Y[2]={0,1},Rotation[4]={0,0,0,0};
};
inline The8Frame The8SlotFrame(const The8Slot& Slot,const Frame& Air,double FixedX,double FixedY){
    The8Frame Out;
    if(!Slot.Authenticated||!Air.Valid||!Finite(Air.Amplitude)||Air.Amplitude<0||Air.Amplitude>1||
       !Finite(FixedX)||!Finite(FixedY)||std::abs(std::hypot(FixedX,FixedY)-1.)>1e-3||
       Slot.ActiveMask>15)return Out;
    for(unsigned I=0;I<4;++I){
        if(!Finite(Slot.Authored[I])||Slot.Authored[I]<0)return Out;
        Out.Rotation[I]=Slot.Authored[I];
    }
    if(!Slot.PPEnabled){Out.Valid=true;return Out;} // root/base never rewritten
    if(!Slot.ActiveMask)return Out;
    // Actual fixed-heading optical processes avoid a time*UV phase jump when
    // basis changes. A moving/reversed owner requires separate continuity proof.
    if(Air.Amplitude>0&&(std::abs(Air.X-FixedX)>1e-3||std::abs(Air.Y-FixedY)>1e-3))return Out;
    Out.X[0]=FixedX;Out.X[1]=FixedY;
    Out.Y[0]=-FixedY;Out.Y[1]=FixedX;
    for(unsigned I=0;I<4;++I)if(Slot.ActiveMask&(1u<<I))Out.Rotation[I]*=Air.Amplitude;
    Out.ActiveMask=Slot.ActiveMask;Out.Write=true;Out.Valid=true;
    return Out;
}
}

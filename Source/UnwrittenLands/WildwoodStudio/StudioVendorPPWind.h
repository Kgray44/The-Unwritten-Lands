#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace WildwoodStudio::VendorPP {
// Graph audit must establish direction and independent displacement amplitude
// semantics. A time-multiplied frequency input is NOT a gust amplitude.
enum class ControlKind { Unknown, DirectionVector, DisplacementAmplitude, TimeFrequency };
struct Calibration {
    bool GraphVerified=false, RootAndIndependentWoodVerified=false, RuntimeMaterialVerified=false;
    bool WorldDirectionVerified=false, ReversalVerified=false, NoTimePhaseJump=false;
    ControlKind VectorKind=ControlKind::Unknown, ScalarKind=ControlKind::Unknown;
    // Columns of the measured world->shader horizontal axis transform.
    double XX=0,XY=0,YX=0,YY=0;
    // Measured control values; no extrapolation or guessed m/s scaling.
    static constexpr std::size_t Count=4;
    double Speed[Count]={0,0,0,0}, Gain[Count]={0,0,0,0};
};
struct OwnerSample {double X=0,Y=0,Seconds=0;bool Valid=false;};
struct Frame {double X=0,Y=0,Amplitude=0,Seconds=0;bool Valid=false;};
inline bool Finite(double V){return std::isfinite(V);}
inline bool ValidCalibration(const Calibration& C){
    if(!C.GraphVerified||!C.RootAndIndependentWoodVerified||!C.RuntimeMaterialVerified||
       !C.WorldDirectionVerified||!C.ReversalVerified||!C.NoTimePhaseJump||
       C.VectorKind!=ControlKind::DirectionVector||C.ScalarKind!=ControlKind::DisplacementAmplitude)return false;
    if(!Finite(C.XX)||!Finite(C.XY)||!Finite(C.YX)||!Finite(C.YY))return false;
    const auto Len=[](double A,double B){return std::hypot(A,B);};
    if(std::abs(Len(C.XX,C.YX)-1.)>1e-3||std::abs(Len(C.XY,C.YY)-1.)>1e-3||
       std::abs(C.XX*C.XY+C.YX*C.YY)>1e-3)return false;
    if(C.Speed[0]!=0.||C.Gain[0]!=0.)return false;
    for(std::size_t I=0;I<C.Count;++I){
        if(!Finite(C.Speed[I])||!Finite(C.Gain[I])||C.Gain[I]<0.)return false;
        if(I&&(!(C.Speed[I]>C.Speed[I-1])||C.Gain[I]<C.Gain[I-1]))return false;
    }
    return true;
}
inline Frame Resolve(const Calibration& C,const OwnerSample& Air,double Now){
    Frame Out;
    if(!ValidCalibration(C)||!Air.Valid||!Finite(Air.X)||!Finite(Air.Y)||
       !Finite(Air.Seconds)||!Finite(Now)||std::abs(Air.Seconds-Now)>.05)return Out;
    const double Speed=std::hypot(Air.X,Air.Y);
    if(Speed>C.Speed[C.Count-1])return Out; // unqualified actual forcing, hold
    Out.Seconds=Air.Seconds;
    if(Speed==0.){Out.Valid=true;return Out;}
    const auto Upper=std::lower_bound(C.Speed,C.Speed+C.Count,Speed);
    const auto I=static_cast<std::size_t>(Upper-C.Speed);if(I==0||I>=C.Count)return Out;
    const double T=(Speed-C.Speed[I-1])/(C.Speed[I]-C.Speed[I-1]);
    Out.Amplitude=C.Gain[I-1]+T*(C.Gain[I]-C.Gain[I-1]);
    Out.X=(C.XX*Air.X+C.XY*Air.Y)/Speed;
    Out.Y=(C.YX*Air.X+C.YY*Air.Y)/Speed;
    Out.Valid=Finite(Out.X)&&Finite(Out.Y)&&Finite(Out.Amplitude);
    return Out;
}
}

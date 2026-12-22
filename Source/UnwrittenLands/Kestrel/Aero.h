#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace Kestrel
{
constexpr double Pi=3.14159265358979323846,Gravity=9.81;
struct Vec{
    double x=0,y=0,z=0;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(double s)const{return {x*s,y*s,z*s};}
    double Dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
    Vec Cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double Length()const{return std::sqrt(Dot(*this));}
    bool Finite(double Limit=1.e6)const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z)&&std::abs(x)<=Limit&&std::abs(y)<=Limit&&std::abs(z)<=Limit;}
    bool operator==(const Vec&)const=default;
};
struct Attitude{double Yaw=0,Pitch=0,Bank=0;bool operator==(const Attitude&)const=default;};
struct Frame{Vec Chord,Span,Normal;};
inline bool ValidAttitude(const Attitude& A){
    return std::isfinite(A.Yaw)&&std::abs(A.Yaw)<=Pi&&std::isfinite(A.Pitch)&&std::abs(A.Pitch)<=Pi/2&&
        std::isfinite(A.Bank)&&std::abs(A.Bank)<=Pi/2;
}
inline Frame Basis(Attitude A){
    const Vec C{std::cos(A.Pitch)*std::cos(A.Yaw),std::cos(A.Pitch)*std::sin(A.Yaw),std::sin(A.Pitch)};
    const Vec R{-std::sin(A.Yaw),std::cos(A.Yaw),0};
    const Vec N=C.Cross(R),S=R*std::cos(A.Bank)-N*std::sin(A.Bank);
    return {C,S,C.Cross(S)};
}
struct Coefficient{double AlphaRad=0,CL=0,CD=0;bool operator==(const Coefficient&)const=default;};
struct Profile{
    std::size_t Count=0;
    std::array<Coefficient,16> Points{};
    bool TotalDrag=false;
    double StallRad=.26;
    bool operator==(const Profile&)const=default;
};
inline bool ValidProfile(const Profile& P){
    if(P.Count<3||P.Count>P.Points.size()||!std::isfinite(P.StallRad)||P.StallRad<=0||P.StallRad>=Pi/2)return false;
    for(std::size_t I=0;I<P.Count;++I){
        const auto C=P.Points[I];
        if(!std::isfinite(C.AlphaRad)||std::abs(C.AlphaRad)>Pi/2||!std::isfinite(C.CL)||std::abs(C.CL)>3||
           !std::isfinite(C.CD)||C.CD<.005||C.CD>3||(I&&C.AlphaRad<=P.Points[I-1].AlphaRad))return false;
    }
    return P.Points[0].AlphaRad<0&&P.Points[P.Count-1].AlphaRad>P.StallRad;
}
inline Coefficient Evaluate(const Profile& P,double A){
    if(!ValidProfile(P)||!std::isfinite(A))return {};
    if(A<=P.Points[0].AlphaRad)return P.Points[0];
    for(std::size_t I=1;I<P.Count;++I){
        const auto L=P.Points[I-1],R=P.Points[I];
        if(A<=R.AlphaRad){
            const auto T=(A-L.AlphaRad)/(R.AlphaRad-L.AlphaRad);
            return {A,L.CL+T*(R.CL-L.CL),L.CD+T*(R.CD-L.CD)};
        }
    }
    return P.Points[P.Count-1];
}
struct Rig{
    double MassKg=92,AreaM2=12,SpanM=8,Efficiency=.74,OpenSeconds=1.10;
    Profile Curve{};
    double RollResponse=1.; // bounded relative attitude rate, derived by assembly owner
    double FoldSeconds=0.; // zero preserves existing assembly-derived timing
};
inline Rig StockRig(){
    Rig R;R.Curve.Count=9;
    R.Curve.Points={{{-1.55,0,1.2},{-.5,-.5,.40},{-.25,-.85,.09},{0,.15,.045},
        {.20,1.1,.052},{.26,1.24,.07},{.45,.76,.23},{.8,.38,.68},{1.55,0,1.25}}};
    return R;
}
inline bool ValidRig(const Rig& R){
    const auto V=[](double x,double a,double b){return std::isfinite(x)&&x>=a&&x<=b;};
    return V(R.MassKg,25,300)&&V(R.AreaM2,2,35)&&V(R.SpanM,2,20)&&V(R.Efficiency,.3,1)&&
        V(R.SpanM*R.SpanM/R.AreaM2,1,20)&&V(R.OpenSeconds,.3,5)&&V(R.RollResponse,.3,2)&&(R.FoldSeconds==0||V(R.FoldSeconds,.3,5))&&ValidProfile(R.Curve);
}
struct ForceSample{
    bool Valid=false;
    double SpeedMs=0,PressurePa=0,AlphaRad=0,BetaRad=0,CL=0,CD=0,AreaM2=0,LiftN=0,DragN=0,LoadFactor=0;
    bool Stalled=false;
    Vec Lift{},Drag{},Total{},Acceleration{};
};
inline double Smooth01(double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);}
inline ForceSample Forces(const Rig& R,Vec Velocity,Vec Wind,double Density,Attitude A,double Open,double FlapDrag=0.){
    if(!ValidRig(R)||!Velocity.Finite(200)||!Wind.Finite(100)||!ValidAttitude(A)||
       !std::isfinite(Density)||Density<.3||Density>1.6||!std::isfinite(Open)||Open<0||Open>1||!std::isfinite(FlapDrag)||FlapDrag<0||FlapDrag>.35)return {};
    const auto U=Velocity-Wind;const auto V=U.Length();
    if(V>200)return {};
    ForceSample F;F.Valid=true;F.SpeedMs=V;
    F.PressurePa=.5*Density*V*V;
    F.AreaM2=R.AreaM2*Smooth01(Open);
    if(V<1.e-5||Open<=0)return F;
    const auto B=Basis(A);const auto Direction=U*(1./V);const auto Forward=Direction.Dot(B.Chord);
    const auto Across=std::clamp(Direction.Dot(B.Span),-1.,1.);
    F.AlphaRad=std::atan2(-Direction.Dot(B.Normal),Forward);
    F.BetaRad=std::asin(Across);
    const auto C=Evaluate(R.Curve,F.AlphaRad);
    // Suppress normal-flow lift smoothly near reverse and spanwise flow;
    // high-incidence residual drag remains bounded. No back extrapolation.
    const auto LiftBlend=Smooth01(Forward/.25);
    const auto Projection=B.Normal-Direction*B.Normal.Dot(Direction);const auto P=Projection.Length();
    F.CL=C.CL*LiftBlend;
    if(P<1.e-8)F.CL=0;
    const auto AR=R.SpanM*R.SpanM/R.AreaM2;
    F.CD=C.CD*LiftBlend+.65*(1-LiftBlend)+FlapDrag;
    if(!R.Curve.TotalDrag)F.CD+=F.CL*F.CL/(Pi*R.Efficiency*AR);
    F.LiftN=F.PressurePa*F.AreaM2*F.CL;F.DragN=F.PressurePa*F.AreaM2*F.CD;
    if(P>=1.e-8)F.Lift=Projection*(F.LiftN/P);
    F.Drag=Direction*(-F.DragN);F.Total=F.Lift+F.Drag;
    F.Acceleration=F.Total*(1./R.MassKg);
    F.LoadFactor=F.Lift.Length()/(R.MassKg*Gravity);
    F.Stalled=std::abs(F.AlphaRad)>=R.Curve.StallRad||Forward<.25;
    return F;
}
}

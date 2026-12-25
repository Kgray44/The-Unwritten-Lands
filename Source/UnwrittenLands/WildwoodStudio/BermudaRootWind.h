#pragma once
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::Ecology::BermudaWind
{
// Pure opt-in deformation math, input is actual local air m/s. Never creates a wind
// field, changes physics, or activates a material. Axes fixed to patch tangent frame.
inline constexpr double Pi=3.14159265358979323846,ReferenceHeightM=.09775;
inline constexpr unsigned RootCount=762;
struct V3 {double X=0.,Y=0.,Z=0.;};
inline V3 operator+(V3 A,V3 B){return {A.X+B.X,A.Y+B.Y,A.Z+B.Z};}
inline V3 operator-(V3 A,V3 B){return {A.X-B.X,A.Y-B.Y,A.Z-B.Z};}
inline V3 operator*(V3 A,double S){return {A.X*S,A.Y*S,A.Z*S};}
inline double Dot(V3 A,V3 B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline bool Finite(V3 A){return std::isfinite(A.X)&&std::isfinite(A.Y)&&std::isfinite(A.Z);}
inline double Frac(double X){return X-std::floor(X);}
struct Input
{
    bool ActualWindAvailable=false;
    V3 WindMps{},RootWorldM{},PatchNormal{0.,0.,1.};
    double HeightM=0.,TimeS=0.,OrdinalUV=0.;
};
inline V3 OffsetM(const Input& I)
{
    if(!I.ActualWindAvailable||!Finite(I.WindMps)||!Finite(I.RootWorldM)||!Finite(I.PatchNormal)||!std::isfinite(I.HeightM+I.TimeS+I.OrdinalUV)||
       I.HeightM<=0.||I.HeightM>.153||I.OrdinalUV<0.||I.OrdinalUV>=1.||std::abs(Dot(I.PatchNormal,I.PatchNormal)-1.)>.001)return {};
    const unsigned Ordinal=unsigned(std::floor(double(RootCount)*I.OrdinalUV));
    if(Ordinal>=RootCount||std::abs(I.OrdinalUV-(double(Ordinal)+.5)/double(RootCount))>2.e-7)return {};
    const V3 Tangent=I.WindMps-I.PatchNormal*Dot(I.WindMps,I.PatchNormal);
    const double Speed=std::sqrt(Dot(Tangent,Tangent));if(!std::isfinite(Speed)||Speed<=1.e-6)return {};
    // Bounded aerodynamic response in actual wind speed; range chosen for pilot,
    // not measured botanical stiffness. Per-root phase and stiffness are stable.
    const double Stiffness=.78+.44*Frac((double(Ordinal)+1.)*.61803398875);
    const double Phase=2.*Pi*Frac((double(Ordinal)+1.)*.754877666+I.RootWorldM.X*.21+I.RootWorldM.Y*.13);
    const double Speed2=Speed*Speed;if(!std::isfinite(Speed2))return {};
    const double Theta=std::clamp(std::atan(.105*Speed2/(1.+.22*Speed2))/Stiffness*(.86+.14*std::sin(2.*Pi*(.9+.08*Speed)*I.TimeS+Phase)),0.,.58);
    const double Bent=Theta*std::clamp(I.HeightM/ReferenceHeightM,0.,1.);
    // Root stays mathematically fixed; simple bending arc approximation with
    // length-preserving centerline displacement. No whole patch transform.
    return Tangent*(I.HeightM*std::sin(Bent)/Speed)+I.PatchNormal*(I.HeightM*(std::cos(Bent)-1.));
}
}

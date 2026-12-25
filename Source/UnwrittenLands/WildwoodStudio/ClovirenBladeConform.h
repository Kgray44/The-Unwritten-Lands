#pragma once
#include "AuthoredGrassFamily.h"
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace WildwoodStudio::Ecology::ClovirenBladeConform
{
// One immutable blade ordinal per actual connected source component.
// Source UV0, positions, topology, normals/tangents, colors and material stay
// intact. Each blade translates rigidly along world vertical only. Actual
// renderer WPO, Nanite GPU lane and root markers require independent proof.
inline constexpr unsigned Slots=48,EnableSlot=48,CustomFloats=49;
inline constexpr float OrdinalMarker=.625f,EnableMarker=1.f;
inline constexpr double MaxTravelM=.06;
struct Point{double X=0.,Y=0.,Z=0.;};
struct Seat {
    bool Valid=false;double X=0.,Y=0.,Z=0.,Yaw=0.,NX=0.,NY=0.,NZ=1.,MaxTravel=0.,MaxEncodedResidualM=0.;
    unsigned RootCount=0;std::array<float,CustomFloats> Data{};
    std::vector<Point> RootGround;
    std::vector<BermudaOrganicBeds::Point> XY;
};
inline bool Finite(Point P){return std::isfinite(P.X)&&std::isfinite(P.Y)&&std::isfinite(P.Z);}
inline unsigned DecodeOrdinal(float U,float V)
{
    if(!std::isfinite(U)||!std::isfinite(V)||V!=OrdinalMarker||U<0.f||U>=float(Slots)||std::floor(U)!=U)return Slots;
    return unsigned(U);
}
inline double DecodeWorldZM(const Seat& S,unsigned Ordinal)
{return S.Valid&&Ordinal<S.RootCount&&S.Data[EnableSlot]==EnableMarker?double(S.Data[Ordinal])*.01:0.;}
template<class Sampler,class LightAt,class PatchAt,class FootClear,class RootClear>
Seat Fit(const AuthoredGrassFamily::Source& Source,double X,double Y,double Yaw,
         const Sampler& Sample,const LightAt& Light,const PatchAt& Patch,const FootClear& Clear,
         const RootClear& ClearRoot,const BermudaOrganicBeds::RootIndex& Index)
{
    namespace A=AuthoredGrassFamily;
    Seat Out;if(!A::TrialEligible(Source)||Source.Kind!=A::Family::ClovirenNanite||Source.Mode!=A::Wind::AuthoredWPO||
       (Source.Roots.size()!=47&&Source.Roots.size()!=48)||!std::isfinite(X+Y+Yaw))return Out;
    const auto Center=Sample(X,Y);if(!A::Suitable(Source,Center,Light(X,Y,Center),Patch(X,Y))||!Clear(X,Y,Source.NativeRadiusM))return Out;
    const double L=std::sqrt(Center.NormalX*Center.NormalX+Center.NormalY*Center.NormalY+Center.NormalZ*Center.NormalZ);
    if(!std::isfinite(L)||L<.99||L>1.01)return Out;
    const Point N{Center.NormalX/L,Center.NormalY/L,Center.NormalZ/L};
    const double C=std::cos(Yaw),Q=std::sin(Yaw),Dot=C*N.X+Q*N.Y;
    const Point A0{C-Dot*N.X,Q-Dot*N.Y,-Dot*N.Z};const double UL=std::sqrt(A0.X*A0.X+A0.Y*A0.Y+A0.Z*A0.Z);
    if(!std::isfinite(UL)||UL<.9)return Out;
    const Point U{A0.X/UL,A0.Y/UL,A0.Z/UL},V{N.Y*U.Z-N.Z*U.Y,N.Z*U.X-N.X*U.Z,N.X*U.Y-N.Y*U.X};
    std::array<double,Slots> Required{};double Lo=std::numeric_limits<double>::infinity(),Hi=-Lo;
    for(std::size_t I=0;I<Source.Roots.size();++I){
        const auto& R=Source.Roots[I];
        const Point Local{U.X*R.X+V.X*R.Y+N.X*R.Z,U.Y*R.X+V.Y*R.Y+N.Y*R.Z,U.Z*R.X+V.Z*R.Y+N.Z*R.Z};
        const double PX=X+Local.X,PY=Y+Local.Y;const auto H=Sample(PX,PY);
        if(!Finite(Local)||!A::Suitable(Source,H,Light(PX,PY,H),Patch(PX,PY))||!ClearRoot(PX,PY,.004))return {};
        Required[I]=H.HeightM-Local.Z;Lo=std::min(Lo,Required[I]);Hi=std::max(Hi,Required[I]);
        Out.RootGround.push_back({PX,PY,H.HeightM});Out.XY.push_back({PX,PY});
    }
    // Use the minimax common base. Every physical bottom gets its own exact
    // residual; no root may be clipped, stretched, deleted or sunk.
    if(!std::isfinite(Lo+Hi)||(Hi-Lo)*.5>MaxTravelM||!Index.Clears(Out.XY))return {};
    Out.Z=(Hi+Lo)*.5;Out.X=X;Out.Y=Y;Out.Yaw=Yaw;Out.NX=N.X;Out.NY=N.Y;Out.NZ=N.Z;Out.RootCount=unsigned(Source.Roots.size());
    for(unsigned I=0;I<Out.RootCount;++I){
        const double D=Required[I]-Out.Z;Out.Data[I]=float(D*100.);
        const double Encoded=double(Out.Data[I])*.01;
        if(!std::isfinite(Encoded)||std::abs(Encoded)>MaxTravelM+1.e-8)return {};
        Out.MaxTravel=std::max(Out.MaxTravel,std::abs(Encoded));Out.MaxEncodedResidualM=std::max(Out.MaxEncodedResidualM,std::abs(Encoded-D));
    }
    if(Out.MaxEncodedResidualM>1.e-7)return {};
    Out.Data[EnableSlot]=EnableMarker;Out.Valid=true;return Out;
}
}

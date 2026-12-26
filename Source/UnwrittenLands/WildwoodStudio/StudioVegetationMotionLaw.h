#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
// Future opt-in presentation study only. No weather writer, synthetic gust,
// geometry generation, gameplay contact or native default is introduced.
namespace WildwoodStudio::VegetationMotion {
struct V2 {double X=0.,Y=0.;};
inline bool Finite(V2 P){return std::isfinite(P.X)&&std::isfinite(P.Y);}
struct Identity {std::uint64_t World=0,Terrain=0,Weather=0,Canopy=0; bool operator==(const Identity&)const=default;};
struct Node {
 Identity Id{};V2 WorldM{},WindMps{};double HeightM=0.,Seconds=0.,Gust=0.;
 bool Valid=false,TerrainAvailable=false,CanopyAvailable=false;
};
inline constexpr double MaxAgeS=1.5,MaxPairS=.75;
inline bool Valid(const Node& N,double Now){
 return N.Valid&&N.TerrainAvailable&&N.Id.World&&N.Id.Terrain&&N.Id.Weather&&Finite(N.WorldM)&&Finite(N.WindMps)&&
 std::isfinite(N.HeightM)&&std::isfinite(N.Seconds)&&N.Seconds>=0.&&std::isfinite(N.Gust)&&N.Gust>=0.&&N.Gust<=1.&&
 std::isfinite(Now)&&Now>=N.Seconds&&Now-N.Seconds<=MaxAgeS;
}
// A visual material may use this *already gust-adjusted* owner velocity. The
// gust scalar is telemetry only; never multiply it into WindMps a second time.
struct Wind {V2 Mps{};double Gust=0.,Seconds=0.;bool Valid=false,CanopyAvailable=false;};
inline Wind Interpolate(const Node& A,const Node& B,double DisplaySeconds,double Now){
 if(!Valid(A,Now)||!Valid(B,Now)||!(A.Id==B.Id)||A.WorldM.X!=B.WorldM.X||A.WorldM.Y!=B.WorldM.Y||
    A.HeightM!=B.HeightM||B.Seconds<=A.Seconds||B.Seconds-A.Seconds>MaxPairS||
    !std::isfinite(DisplaySeconds)||DisplaySeconds<A.Seconds||DisplaySeconds>B.Seconds)return {};
 const double T=(DisplaySeconds-A.Seconds)/(B.Seconds-A.Seconds);
 return {{std::lerp(A.WindMps.X,B.WindMps.X,T),std::lerp(A.WindMps.Y,B.WindMps.Y,T)},std::lerp(A.Gust,B.Gust,T),DisplaySeconds,true,A.CanopyAvailable&&B.CanopyAvailable};
}
// Actual event from an observed grounded sole; renderer-only bend recovery.
// A finite lifetime and C1 end window prevent abrupt disappearing events.
// The oscillator decays at a fixed world location, never moves with camera.
// Displacement magnitude is still capped by the exact future source material.
inline constexpr unsigned MaxContacts=16;
inline constexpr double ContactLifetimeS=1.6;
struct Contact {V2 WorldM{},Direction{};double Seconds=0.,RadiusM=0.,Strength=0.;std::uint64_t Id=0;};
inline double Recovery(double Age){
 if(!std::isfinite(Age)||Age<0.||Age>=ContactLifetimeS)return 0.;
 constexpr double Damping=3.3,Omega=8.;
 const double T=std::clamp((Age-1.2)/.4,0.,1.);
 const double Window=1.-T*T*(3.-2.*T);
 return std::exp(-Damping*Age)*(std::cos(Omega*Age)+(Damping/Omega)*std::sin(Omega*Age))*Window;
}
inline V2 EvaluateContact(const Contact& E,V2 WorldM,double Now){
 if(!E.Id||!Finite(WorldM)||!Finite(E.WorldM)||!Finite(E.Direction)||!std::isfinite(E.Seconds)||!std::isfinite(Now)||
 !std::isfinite(E.RadiusM)||E.RadiusM<=0.||E.RadiusM>1.||!std::isfinite(E.Strength)||E.Strength<0.||E.Strength>1.)return {};
 const double L=std::hypot(E.Direction.X,E.Direction.Y);
 if(!std::isfinite(L)||std::abs(L-1.)>.001)return {};
 const double R=std::hypot(WorldM.X-E.WorldM.X,WorldM.Y-E.WorldM.Y)/E.RadiusM;
 if(R>=1.)return {};
 const double Fade=(1.-R*R)*(1.-R*R),K=E.Strength*Fade*Recovery(Now-E.Seconds);
 return {K*E.Direction.X,K*E.Direction.Y};
}
inline V2 ContactSum(const std::array<Contact,MaxContacts>& Trail,V2 WorldM,double Now){
 V2 Sum{};for(const auto& E:Trail){const auto P=EvaluateContact(E,WorldM,Now);Sum.X+=P.X;Sum.Y+=P.Y;}
 const double L=std::hypot(Sum.X,Sum.Y);
 if(L>1.){Sum.X/=L;Sum.Y/=L;}return Sum;
}
// Existing sole owner supplies the actual contact and queried native root.
// Smooth attack followed by the reviewed signed damped recovery. No extra
// contacts, field owner or source stock. Time is elapsed from actual sole.
inline constexpr double RootAttackS=.16,RootRecoveryDurationS=RootAttackS+ContactLifetimeS;
inline double RootRecoveryVisual(const Contact& E,V2 RootM,double Age){
 if(!std::isfinite(Age)||Age<0.||Age>=RootRecoveryDurationS)return 0.;
 const double T=std::clamp(Age/RootAttackS,0.,1.);
 const double Ramp=T*T*(3.-2.*T);
 const auto V=EvaluateContact(E,RootM,E.Seconds+std::max(0.,Age-RootAttackS));
 return Ramp*(V.X*E.Direction.X+V.Y*E.Direction.Y);
}
}

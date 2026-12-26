#pragma once
// Optional ranking only: never wet/slope/support/clearance acceptance.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <type_traits>
#include <vector>
namespace WildwoodStudio::RiverSuccession {
inline constexpr unsigned ShoreBandGridSide=12u,ShoreBandCenterCap=144u;
inline std::uint64_t ShoreBandMix(std::uint64_t V){V^=V>>30;V*=0xbf58476d1ce4e5b9ull;V^=V>>27;V*=0x94d049bb133111ebull;return V^(V>>31);}
inline double ShoreBandRandom(std::uint64_t V){return double(ShoreBandMix(V)>>11)*0x1.0p-53;}
inline double ShoreBandNoise(double X,double Y,double Step,std::uint64_t Seed){
 const int I=int(std::floor(X/Step)),J=int(std::floor(Y/Step));const auto Smooth=[](double A){return A*A*(3.-2.*A);};
 const double U=Smooth(X/Step-I),V=Smooth(Y/Step-J);
 const auto H=[&](int A,int B){return ShoreBandRandom(Seed^(std::uint64_t(std::uint32_t(A))<<32)^std::uint32_t(B));};
 return (1.-V)*((1.-U)*H(I,J)+U*H(I+1,J))+V*((1.-U)*H(I,J+1)+U*H(I+1,J+1));
}
struct ShoreBandCandidate{unsigned Slot=0;double X=0.,Y=0.,Yaw=0.,Weight=0.,Rank=0.,Parent=0.,Distance=0.;};
template<class Sample,class ParentHint=std::nullptr_t>
std::vector<ShoreBandCandidate> BuildShoreBandCandidates(std::uint64_t Seed,int TX,int TY,const Sample& sample,const ParentHint& parentHint=nullptr){
 std::vector<ShoreBandCandidate> C;C.reserve(ShoreBandCenterCap);constexpr double Pi=3.141592653589793;
 const double Step=16./ShoreBandGridSide;
 const auto Key=ShoreBandMix(Seed^0x42414e4452414e4bull^(std::uint64_t(std::uint32_t(TX))<<32)^std::uint32_t(TY));
 for(unsigned Slot=0;Slot<ShoreBandCenterCap;++Slot){
  const auto H=ShoreBandMix(Key+Slot*0x9e3779b97f4a7c15ull);const double X=16.*TX+(double(Slot%ShoreBandGridSide)+.5)*Step+.48*(ShoreBandRandom(H^17)-.5),Y=16.*TY+(double(Slot/ShoreBandGridSide)+.5)*Step+.48*(ShoreBandRandom(H^29)-.5);
  const auto G=sample(X,Y);if(!G.Valid||G.Wet||G.Channel||G.DepthM>.001||G.DrainageM<=.35||G.NZ<=.02||std::hypot(G.NX,G.NY)/G.NZ>.25)continue;
  double Nearest=7.,Yaw=0.,WetX=0.,WetY=0.;
  // Mean physical wetward direction at first actual wet ring, not a noisy
  // first-hit direction across curved banks. Ambiguous bays hold nearest axis.
  for(double Radius:{1.5,3.,4.5,6.}){
   unsigned Seen=0;for(unsigned K=0;K<8;++K){const double A=2.*Pi*double(K)/8.;const auto Q=sample(X+Radius*std::cos(A),Y+Radius*std::sin(A));if(Q.Valid&&Q.Wet&&Q.DepthM>=.10){if(!Seen)Yaw=A+Pi*.5;WetX+=std::cos(A);WetY+=std::sin(A);++Seen;}}
   if(Seen){Nearest=Radius;break;}
  }
  if(Nearest>6.)continue;
  if(std::hypot(WetX,WetY)>.35)Yaw=std::atan2(WetY,WetX)+Pi*.5;
  // Continuous along-bank patch support with soft gaps, no hard 8m cells.
  const double Patch=.74*ShoreBandNoise(X,Y,8.,Seed^0x534544494d454e54ull)+.26*ShoreBandNoise(X,Y,3.,Seed^0x53484f5245474150ull);
  if(Patch<.14)continue;
  double Roughness=0.;unsigned Samples=0;
  // Actual local tangent residual only ranks suitable sites. The existing
  // source-area plane fit, full drainage and endpoint gates remain mandatory.
  for(double DY:{-.65,.65})for(double DX:{-.65,.65}){const auto Q=sample(X+DX,Y+DY);if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||Q.DrainageM<=.35)continue;const double Pred=G.HeightM-(G.NX*DX+G.NY*DY)/G.NZ;Roughness=std::max(Roughness,std::abs(Q.HeightM-Pred));++Samples;}
  const double Flat=Samples==4?1./(1.+Roughness/.025):0.;
  double Parent=0.;if constexpr(!std::is_same_v<ParentHint,std::nullptr_t>){const double P=parentHint(X,Y);if(std::isfinite(P))Parent=std::clamp(P,0.,1.);}
  const double Weight=(.72+.27*Patch)*(1.-.38*Nearest/6.);
  const double Rank=.52*Flat+.22*Patch+.16*(1.-Nearest/6.)+.10*Parent;
  C.push_back({Slot,X,Y,Yaw,Weight,Rank,Parent,Nearest});
 }
 std::sort(C.begin(),C.end(),[](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Slot<B.Slot;});return C;
}
}

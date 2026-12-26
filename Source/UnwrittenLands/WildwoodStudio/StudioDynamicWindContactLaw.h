#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::DynamicWindContactStudy {
inline constexpr unsigned MaxAssets=3,MaxTracksPerAsset=4,SharedPoses=8;
inline constexpr std::uint64_t MaxTransforms=262144;
struct V{double X=0.,Y=0.,Z=0.;};
inline bool Finite(V P){return std::isfinite(P.X)&&std::isfinite(P.Y)&&std::isfinite(P.Z);}
struct Capsule{V A{},B{};double RadiusCm=0.;bool Valid=false;};
inline Capsule ActualCapsule(V Center,V Up,double RadiusCm,double HalfHeightCm,bool Grounded){
 if(!Grounded||!Finite(Center)||!Finite(Up)||!std::isfinite(RadiusCm)||!std::isfinite(HalfHeightCm)||
 RadiusCm<=0.||RadiusCm>100.||HalfHeightCm<RadiusCm||HalfHeightCm>150.)return {};
 const double L=std::sqrt(Up.X*Up.X+Up.Y*Up.Y+Up.Z*Up.Z);
 if(std::abs(L-1.)>.001)return {};
 const double H=HalfHeightCm-RadiusCm;
 return {{Center.X-Up.X*H,Center.Y-Up.Y*H,Center.Z-Up.Z*H},{Center.X+Up.X*H,Center.Y+Up.Y*H,Center.Z+Up.Z*H},RadiusCm,true};
}
struct Budget{
 unsigned Sources=0;std::uint64_t Transforms=0;
 bool Add(unsigned Bones,int Min,int Max,unsigned ActualInitialPoses){
  // Actual UE pool ceiling, not merely its initial commitment.
  if(!Bones||Bones>65535||Min<0||Max<=0||Max>int(MaxTracksPerAsset)||Min>Max||
     ActualInitialPoses!=SharedPoses+unsigned(Min)||Sources>=MaxAssets)return false;
  const auto Cost=2ull*Bones*(SharedPoses+unsigned(Max));
  if(Cost>MaxTransforms-Transforms)return false;
  Transforms+=Cost;++Sources;return true;
 }
};
}

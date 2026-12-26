#pragma once
#include "HanamiNaturalPassage.h"
namespace WildwoodStudio::HanamiPassage {
// A conservative swept camera centre against the exact reviewed lower-wood
// source occupied cells. This is not a new body collider or full crown proof.
struct CameraSweep {bool Valid=false,Hit=false,StartsInside=false;double Fraction=1.;unsigned Cells=0;};
inline CameraSweep KnownWoodCameraRay(const Profile& P,GroundPoint Start,GroundPoint End,double Radius){
 CameraSweep Out;if(!P.Valid()||!std::isfinite(Start.X+Start.Y+Start.Z+End.X+End.Y+End.Z+Radius)||Radius<.12||Radius>.40)return Out;
 const double DX=End.X-Start.X,DY=End.Y-Start.Y,DZ=End.Z-Start.Z;
 if(std::hypot(std::hypot(DX,DY),DZ)>12.)return Out;
 Out.Valid=true;
 for(const auto& C:P.Cells){
  if(std::max(Start.X,End.X)+Radius<C.X*P.CellM||std::min(Start.X,End.X)-Radius>(C.X+1)*P.CellM||
     std::max(Start.Y,End.Y)+Radius<C.Y*P.CellM||std::min(Start.Y,End.Y)-Radius>(C.Y+1)*P.CellM)continue;
  for(unsigned Band=0;Band<9;++Band){if(!(C.Bands&(1u<<Band)))continue;
   const double Min[]={C.X*P.CellM-Radius,C.Y*P.CellM-Radius,Band*P.BandM-Radius};
   const double Max[]={(C.X+1)*P.CellM+Radius,(C.Y+1)*P.CellM+Radius,(Band+1)*P.BandM+Radius};
   const double S[]={Start.X,Start.Y,Start.Z},D[]={DX,DY,DZ};double Lo=0.,Hi=1.;bool Fits=true;
   for(unsigned A=0;A<3;++A){if(std::abs(D[A])<1.e-12){if(S[A]<Min[A]||S[A]>Max[A]){Fits=false;break;}}else{
    double T0=(Min[A]-S[A])/D[A],T1=(Max[A]-S[A])/D[A];if(T0>T1)std::swap(T0,T1);Lo=std::max(Lo,T0);Hi=std::min(Hi,T1);if(Lo>Hi){Fits=false;break;}}}
   ++Out.Cells;if(!Fits)continue;Out.Hit=true;Out.Fraction=std::min(Out.Fraction,Lo);Out.StartsInside|=Lo==0.;
  }
 }
 return Out;
}
}

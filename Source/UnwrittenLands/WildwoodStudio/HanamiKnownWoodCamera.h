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
// Choose a known occupied outer lower-band cell from the reviewed source.
// Start outside the entire finite lower-wood envelope, not inside a branch.
// Strict positive hit, never an above-slab or no-hit substitute.
struct CameraChallenge {bool Valid=false;GroundPoint Start{},End{};double OuterM=0.;unsigned Band=0;};
inline CameraChallenge FindKnownWoodCameraChallenge(const Profile& P){
 if(!P.Valid())return {};
 double Reach=0.;for(const auto& C:P.Cells)Reach=std::max(Reach,P.CellM*std::hypot(double(std::max(std::abs(C.X),std::abs(C.X+1))),double(std::max(std::abs(C.Y),std::abs(C.Y+1)))));
 for(const auto& C:P.Cells){
  const double X=(C.X+.5)*P.CellM,Y=(C.Y+.5)*P.CellM,R=std::hypot(X,Y);
  if(R<3.)continue;
  for(unsigned Band=6;Band<9;++Band){
   if(!(C.Bands&(1u<<Band)))continue;
   const double Z=(Band+.5)*P.BandM,Scale=(Reach+.5)/R;
   const GroundPoint Start{X*Scale,Y*Scale,Z},End{X,Y,Z};
   const auto Q=KnownWoodCameraRay(P,Start,End,.16);
   if(Q.Valid&&Q.Hit&&!Q.StartsInside&&Q.Fraction>0.&&Q.Fraction<1.)return {true,Start,End,R,Band};
  }
 }
 return {};
}
}

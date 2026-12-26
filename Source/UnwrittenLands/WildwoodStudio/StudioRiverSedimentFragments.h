#pragma once
// Actual native triangle subpatches only; no public asset or runtime admission.
// Geometry and material provenance are sealed privately before native author.
#include "StudioRiverOpenGravel.h"
#include "StudioAdaptiveMesh.h"
#include "StudioRiverShoreDeposition.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace WildwoodStudio::RiverSuccession::SedimentFragments {
struct Form {
 unsigned Id=0;
 double MinX=0.,MaxX=0.,MinY=0.,MaxY=0.,MinZ=0.,MaxZ=0.,Area=0.;
 std::vector<ThinSheetPoint> Points;std::vector<std::array<ThinSheetAxis,2>> Edges;
 bool Valid()const{
  if(!Id||Id>6||!std::isfinite(MinX+MaxX+MinY+MaxY+MinZ+MaxZ+Area)||MaxX-MinX<.30||MaxY-MinY<.30||MaxX-MinX>.95||MaxY-MinY>.95||MaxZ-MinZ<.01||MaxZ-MinZ>.11||Area<.07||Area>.70||Points.size()<64||Points.size()>361)return false;
  unsigned Rim=0,Inside=0;
  for(const auto& P:Points){const auto& C=P.Surface;
   if(!std::isfinite(C.X+C.Y+C.Lower+C.Upper)||C.X<MinX-1.e-8||C.X>MaxX+1.e-8||C.Y<MinY-1.e-8||C.Y>MaxY+1.e-8||C.Lower<MinZ-1.e-8||C.Upper>MaxZ+1.e-8||C.Upper<C.Lower||C.Upper-C.Lower>.035)return false;
   if(P.Rim){if(C.Upper!=C.Lower)return false;++Rim;}else ++Inside;
  }
  if(Rim<12||Inside<24||Edges.size()<12||Edges.size()*2u!=Rim)return false;
  for(const auto& E:Edges){for(const auto& V:E){if(!std::isfinite(V.X+V.Y+V.Z)||V.X<MinX-1.e-8||V.X>MaxX+1.e-8||V.Y<MinY-1.e-8||V.Y>MaxY+1.e-8||V.Z<MinZ-1.e-8||V.Z>MaxZ+1.e-8)return false;}if(E[0].X==E[1].X&&E[0].Y==E[1].Y&&E[0].Z==E[1].Z)return false;}
  return true;
 }
 double Radius()const{return std::hypot(std::max(std::abs(MinX),std::abs(MaxX)),std::max(std::abs(MinY),std::abs(MaxY)));}
};
inline constexpr unsigned TileCap=24,FitCap=96,CheckCap=144,GridSide=20;
template<class Q> ThinSheetReject DryReason(const Q& S){
 if(!S.Valid||S.Wet||S.Channel||S.DepthM>.001||S.DrainageM<=.35)return ThinSheetReject::DryDrainage;
 if(S.NZ<=.02||std::hypot(S.NX,S.NY)/S.NZ>.25)return ThinSheetReject::EndpointSlope;
 return ThinSheetReject::None;
}
template<class Q> bool Dry(const Q& S){return DryReason(S)==ThinSheetReject::None;}
// Exact physical triangle-edge crossings: the transformed true source edge
// and each native ground triangle are piecewise linear. All crossings plus
// interval interiors are evaluated; no smooth heightfield proxy is accepted.
template<class Visit> bool VisitTerrainEdge(const AdaptiveMesh& Mesh,ThinSheetAxis A,ThinSheetAxis B,const Visit& visit){
 const double E=Mesh.HalfExtent(),DX=B.X-A.X,DY=B.Y-A.Y,L2=DX*DX+DY*DY;
 if(L2<=1.e-16||std::min(A.X,B.X)<-E||std::min(A.Y,B.Y)<-E||std::max(A.X,B.X)>=E||std::max(A.Y,B.Y)>=E)return false;
 const int Width=int(E*2.),X0=std::max(0,int(std::floor(std::min(A.X,B.X)+E))-1),X1=int(std::floor(std::max(A.X,B.X)+E)),Y0=std::max(0,int(std::floor(std::min(A.Y,B.Y)+E))-1),Y1=int(std::floor(std::max(A.Y,B.Y)+E));
 const auto& Off=Mesh.CellFaceOffsets();const auto& Extra=Mesh.CellExtraFaceOffsets();const auto& Vert=Mesh.Vertices();const auto& Ind=Mesh.Indices();
 if(Off.size()!=std::size_t(Width)*std::size_t(Width)+1u||Off.front()!=0||Off.back()>Ind.size()||Off.back()%3u)return false;
 if(Extra.empty()){if(Off.back()!=Ind.size())return false;}
 else if(Extra.size()!=Off.size()||Extra.front()!=Off.back()||Extra.back()!=Ind.size())return false;
 std::vector<double> T{0.,1.};const auto Add=[&](double K){if(std::isfinite(K)&&K>=-1.e-10&&K<=1.+1.e-10)T.push_back(std::clamp(K,0.,1.));};
 const auto Cross2=[](double X,double Y,double U,double V){return X*V-Y*U;};
 for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X){const auto K=std::size_t(Y)*std::size_t(Width)+std::size_t(X);
  for(unsigned Pass=0;Pass<(Extra.empty()?1u:2u);++Pass){const auto& Ranges=Pass?Extra:Off;const auto Begin=Ranges[K],End=Ranges[K+1];
   if(Begin>End||(!Pass&&Begin==End)||End>Ind.size()||Begin%3u||End%3u)return false;
  for(std::size_t I=Begin;I<End;I+=3)for(unsigned J=0;J<3;++J){
   const auto& U=Vert[Ind[I+J]];const auto& V=Vert[Ind[I+(J+1)%3u]];
   const double UX=Mesh.X(U)-A.X,UY=Mesh.Y(U)-A.Y,VX=Mesh.X(V)-Mesh.X(U),VY=Mesh.Y(V)-Mesh.Y(U),Den=Cross2(DX,DY,VX,VY);
   if(std::abs(Den)<=1.e-14){if(std::abs(Cross2(UX,UY,DX,DY))<=1.e-12){Add((UX*DX+UY*DY)/L2);Add(((UX+VX)*DX+(UY+VY)*DY)/L2);}continue;}
   const double EdgeT=Cross2(UX,UY,DX,DY)/Den;if(EdgeT>=-1.e-10&&EdgeT<=1.+1.e-10)Add(Cross2(UX,UY,VX,VY)/Den);
  }
 }
 }
 std::sort(T.begin(),T.end());T.erase(std::unique(T.begin(),T.end(),[](double X,double Y){return std::abs(X-Y)<1.e-11;}),T.end());
 const auto At=[&](double K){return visit(A.X+DX*K,A.Y+DY*K,A.Z+(B.Z-A.Z)*K);};
 for(std::size_t I=0;I<T.size();++I){if(!At(T[I]))return false;if(I+1<T.size()&&!At(.5*(T[I]+T[I+1])))return false;}return true;
}
// A separate strict seam policy: original native material triangle subset
// must never float at its cut boundary. All true boundary vertices are used,
// in addition to the occupied original triangle interior columns. Unit scale.
template<class Sample,class Clear> ThinSheetSeat Seat(const Form& F,double X,double Y,double Yaw,const AdaptiveMesh& Mesh,const Sample& sample,const Clear& clear,bool FitPlane){
 ThinSheetSeat Out;if(!F.Valid()||!std::isfinite(X+Y+Yaw))return Out;
 const auto Center=sample(X,Y);Out.Reject=DryReason(Center);if(Out.Reject!=ThinSheetReject::None)return Out;if(!clear(X,Y)){Out.Reject=ThinSheetReject::EndpointClearance;return Out;}
 ThinSheetAxis N=Unit({Center.NX,Center.NY,Center.NZ}),Heading{std::cos(Yaw),std::sin(Yaw),0.};
 if(FitPlane){
  double Cnt=0.,SX=0.,SY=0.,SZ=0.,XX=0.,XY=0.,YY=0.,XZ=0.,YZ=0.;
  const auto Step=std::max<std::size_t>(1,F.Points.size()/24);
  for(std::size_t I=0;I<F.Points.size();I+=Step){const auto& P=F.Points[I].Surface;const double DX=Heading.X*P.X-Heading.Y*P.Y,DY=Heading.Y*P.X+Heading.X*P.Y;const auto Q=sample(X+DX,Y+DY);
   Out.Reject=DryReason(Q);if(Out.Reject!=ThinSheetReject::None)return Out;
   const double Z=Q.HeightM-Center.HeightM;Cnt+=1.;SX+=DX;SY+=DY;SZ+=Z;XX+=DX*DX;XY+=DX*DY;YY+=DY*DY;XZ+=DX*Z;YZ+=DY*Z;}
  if(Cnt<12.){Out.Reject=ThinSheetReject::FittedPlane;return Out;}
  XX-=SX*SX/Cnt;XY-=SX*SY/Cnt;YY-=SY*SY/Cnt;XZ-=SX*SZ/Cnt;YZ-=SY*SZ/Cnt;
  const double Det=XX*YY-XY*XY;if(Det<=1.e-8){Out.Reject=ThinSheetReject::FittedPlane;return Out;}
  const double GX=(XZ*YY-YZ*XY)/Det,GY=(YZ*XX-XZ*XY)/Det;if(!std::isfinite(GX+GY)||std::hypot(GX,GY)>.25){Out.Reject=ThinSheetReject::FittedPlane;return Out;}N=Unit({-GX,-GY,1.});
 }
 const auto AY=Unit(Cross(N,Heading)),AX=Unit(Cross(AY,N));Out.XAxis=AX;Out.YAxis=AY;Out.Normal=N;
 if(N.Z<=.9){Out.Reject=ThinSheetReject::Center;return Out;}
 struct Offset{double Lower=0.,Upper=0.;bool Rim=false;};std::vector<Offset> R;R.reserve(F.Points.size());
 double Low=-1.e9,High=1.e9;
 for(const auto& P:F.Points){const auto& C=P.Surface;Offset A;A.Rim=P.Rim;
  const auto End=[&](double Z,double& O){const double PX=X+AX.X*C.X+AY.X*C.Y+N.X*Z,PY=Y+AX.Y*C.X+AY.Y*C.Y+N.Y*Z;const auto Q=sample(PX,PY);Out.Reject=DryReason(Q);if(Out.Reject!=ThinSheetReject::None)return false;if(!clear(PX,PY)){Out.Reject=ThinSheetReject::EndpointClearance;return false;}O=Q.HeightM-(AX.Z*C.X+AY.Z*C.Y+N.Z*Z);if(!std::isfinite(O)){Out.Reject=ThinSheetReject::Source;return false;}return true;};
  if(!End(C.Lower,A.Lower)||!End(C.Upper,A.Upper))return Out;
  Low=std::max(Low,A.Lower-.03);High=std::min(High,A.Upper+(P.Rim?0.:.10));R.push_back(A);if(P.Rim)++Out.Rim;else ++Out.Interior;
 }
 // Exact continuous cut edge on actual physical triangle crossings.
 // Incorporate into the feasible vertical seat interval, not afterwards.
 std::vector<double> EdgeOffsets;
 const auto World=[&](ThinSheetAxis P){return ThinSheetAxis{X+AX.X*P.X+AY.X*P.Y+N.X*P.Z,Y+AX.Y*P.X+AY.Y*P.Y+N.Y*P.Z,AX.Z*P.X+AY.Z*P.Y+N.Z*P.Z};};
 for(const auto& E:F.Edges){
  if(!VisitTerrainEdge(Mesh,World(E[0]),World(E[1]),[&](double PX,double PY,double Z){const auto Q=sample(PX,PY);Out.Reject=DryReason(Q);if(Out.Reject!=ThinSheetReject::None)return false;if(!clear(PX,PY)){Out.Reject=ThinSheetReject::EndpointClearance;return false;}const double D=Q.HeightM-Z;if(!std::isfinite(D)){Out.Reject=ThinSheetReject::Source;return false;}Low=std::max(Low,D-.03);High=std::min(High,D);EdgeOffsets.push_back(D);return true;})){if(Out.Reject==ThinSheetReject::None)Out.Reject=ThinSheetReject::Source;return Out;}
 }
 if(EdgeOffsets.size()<F.Edges.size()*3u){Out.Reject=ThinSheetReject::Source;return Out;}
 if(Low>High||Out.Rim<12||Out.Interior<24){Out.Reject=ThinSheetReject::SupportInterval;return Out;}
 Out.Z=High;for(const double D:EdgeOffsets){Out.MaxRimGap=std::max(Out.MaxRimGap,Out.Z-D);Out.MaxBurial=std::max(Out.MaxBurial,D-Out.Z);}for(const auto& P:R){const double B=Out.Z-P.Lower,T=Out.Z-P.Upper;Out.MaxBurial=std::max(Out.MaxBurial,-B);Out.MaxVisibleCrest=std::max(Out.MaxVisibleCrest,T);if(P.Rim)Out.MaxRimGap=std::max(Out.MaxRimGap,T);else Out.VisibleInterior+=unsigned(T>=.003);}
 if(Out.VisibleInterior*2<Out.Interior||Out.MaxRimGap>1.e-8||Out.MaxBurial>.03000001||Out.MaxVisibleCrest>.10000001){Out.Reject=ThinSheetReject::VisibleRelief;return Out;}
 Out.Valid=true;Out.Reject=ThinSheetReject::None;return Out;
}
// True rigid projected source bounding prism: all original vertices are
// contained by it. A separating axis with 12cm buffer on EACH fragment is
// sufficient to prove no overlap; unlike circumscribed circles it permits
// adjacent narrow/irregular strips while leaving the physical safety margin.
struct Footprint{std::array<std::array<double,2>,8> Corners{};std::array<ThinSheetAxis,3> Axes{};};
inline Footprint ProjectedFootprint(const Form& F,double X,double Y,const ThinSheetSeat& S){
 Footprint Out;Out.Axes={{S.XAxis,S.YAxis,S.Normal}};unsigned I=0;
 for(double U:{F.MinX,F.MaxX})for(double V:{F.MinY,F.MaxY})for(double H:{F.MinZ,F.MaxZ})Out.Corners[I++]={{X+S.XAxis.X*U+S.YAxis.X*V+S.Normal.X*H,Y+S.XAxis.Y*U+S.YAxis.Y*V+S.Normal.Y*H}};
 return Out;
}
inline bool InsideTile(const Footprint& P,int TX,int TY){
 constexpr double Margin=.12;
 for(const auto& V:P.Corners)if(V[0]<16.*TX+Margin||V[0]>16.*(TX+1)-Margin||V[1]<16.*TY+Margin||V[1]>16.*(TY+1)-Margin)return false;return true;
}
inline bool Separated(const Footprint& A,const Footprint& B){
 constexpr double Separation=.24;
 for(const auto* F:{&A,&B})for(const auto& V:F->Axes){
  const double L=std::hypot(V.X,V.Y);if(L<=1.e-10)continue;const double X=-V.Y/L,Y=V.X/L;
  double ALo=1.e9,AHi=-1.e9,BLo=1.e9,BHi=-1.e9;
  for(const auto& P:A.Corners){const double Q=P[0]*X+P[1]*Y;ALo=std::min(ALo,Q);AHi=std::max(AHi,Q);}
  for(const auto& P:B.Corners){const double Q=P[0]*X+P[1]*Y;BLo=std::min(BLo,Q);BHi=std::max(BHi,Q);}
  if(BLo-AHi>Separation+1.e-8||ALo-BHi>Separation+1.e-8)return true;
 }
 return false;
}
struct Placement{std::uint64_t Id=0;unsigned FormId=0;double X=0.,Y=0.,Yaw=0.,Radius=0.,Area=0.,Crest=0.;ThinSheetSeat Fit;Footprint Foot;};
struct Plan{std::vector<Placement> Seats;unsigned Candidates=0,Checks=0,Fits=0,ProbePairs=0,ProbePositive=0,ProbeQueries=0,RectangleDryRejected=0,RectangleCrestRejected=0;std::array<unsigned,unsigned(ThinSheetReject::Count)> Rejects{};double Area=0.;};
// Actual bounded source form/site preflight, ranking only. The same exact
// full terrain triangle/rim interval and 96-fit cap remain authoritative.
struct ProbeResult{unsigned Good=0,Visible=0,Interior=0;double Slack=-1.;};
template<class Sample> ProbeResult Probe(const Form& F,double X,double Y,double Yaw,const Sample& sample,unsigned& Queries){
 ProbeResult Out;const auto G=sample(X,Y);++Queries;if(!Dry(G))return Out;
 const auto N=Unit({G.NX,G.NY,G.NZ});const ThinSheetAxis Heading{std::cos(Yaw),std::sin(Yaw),0.};const auto AY=Unit(Cross(N,Heading)),AX=Unit(Cross(AY,N));if(N.Z<=.9)return Out;
 std::vector<std::size_t> Rim,Interior;for(std::size_t I=0;I<F.Points.size();++I)(F.Points[I].Rim?Rim:Interior).push_back(I);
 double Lo=-1.e9,Hi=1.e9;std::array<double,16> Surface{};
 const auto End=[&](const ThinSheetPoint& P,bool Boundary,double& Top){
  // The actual native source points, unchanged rigid unit-scale frame.
  const auto& C=P.Surface;const auto Q=sample(X+AX.X*C.X+AY.X*C.Y+N.X*C.Lower,Y+AX.Y*C.X+AY.Y*C.Y+N.Y*C.Lower);++Queries;
  if(!Dry(Q))return false;const double L=Q.HeightM-(AX.Z*C.X+AY.Z*C.Y+N.Z*C.Lower);
  double U=L;if(C.Upper!=C.Lower){const auto V=sample(X+AX.X*C.X+AY.X*C.Y+N.X*C.Upper,Y+AX.Y*C.X+AY.Y*C.Y+N.Y*C.Upper);++Queries;if(!Dry(V))return false;U=V.HeightM-(AX.Z*C.X+AY.Z*C.Y+N.Z*C.Upper);}
  Lo=std::max(Lo,L-.03);Hi=std::min(Hi,U+(Boundary?0.:.10));Top=U;return true;
 };
 for(unsigned I=0;I<12;++I){double Top=0.;if(End(F.Points[Rim[std::size_t(I)*Rim.size()/12u]],true,Top))++Out.Good;else return Out;}
 for(unsigned I=0;I<16;++I){if(End(F.Points[Interior[std::size_t(I)*Interior.size()/16u]],false,Surface[I])){++Out.Good;++Out.Interior;}else return Out;}
 Out.Slack=Hi-Lo;if(Lo<=Hi)for(const double Z:Surface)Out.Visible+=unsigned(Hi-Z>=.003);
 return Out;
}
template<class Sample,class Clear> Plan Build(std::uint64_t Seed,int TX,int TY,const std::vector<Form>& Forms,const AdaptiveMesh& Mesh,const Sample& sample,const Clear& clear){
 Plan Out;if(Forms.size()!=6||!std::all_of(Forms.begin(),Forms.end(),[](const auto& F){return F.Valid();}))return Out;
 struct Candidate{unsigned Slot=0;double X=0.,Y=0.,Yaw=0.,Rank=0.;};
 std::vector<Candidate> C;constexpr double Pi=3.141592653589793;const auto Key=ShoreBandMix(Seed^0x534544494d454e54ull^(std::uint64_t(std::uint32_t(TX))<<32)^std::uint32_t(TY));
 for(unsigned I=0;I<2u*GridSide*GridSide;++I){
  const bool Extra=I>=GridSide*GridSide;const unsigned Cell=I%(GridSide*GridSide);
  const auto H=ShoreBandMix(Key+I*UINT64_C(0x9e3779b97f4a7c15));
  const double X=16.*TX+.8*(double(Cell%GridSide)+.5)+(Extra?(Cell%GridSide%2u?.34:-.34):0.)+.18*(ShoreBandRandom(H^13)-.5),Y=16.*TY+.8*(double(Cell/GridSide)+.5)+(Extra?(Cell/GridSide%2u?-.34:.34):0.)+.18*(ShoreBandRandom(H^29)-.5);
  const auto Q=sample(X,Y);if(!Dry(Q))continue;
  const double Patch=.75*ShoreBandNoise(X,Y,5.,Seed^17)+.25*ShoreBandNoise(X,Y,2.,Seed^29);if(Patch<.28)continue;
  double Dist=7.,WX=0.,WY=0.,Yaw=0.;
  for(double Radius:{.75,1.5,3.,4.5,6.}){unsigned Hits=0;for(unsigned K=0;K<8;++K){const double A=Pi*double(K)/4.;const auto V=sample(X+Radius*std::cos(A),Y+Radius*std::sin(A));if(V.Valid&&V.Wet&&V.DepthM>=.10){if(!Hits)Yaw=A+Pi*.5;++Hits;WX+=std::cos(A);WY+=std::sin(A);}}if(Hits){Dist=Radius;break;}}
  if(Dist>6.)continue;if(std::hypot(WX,WY)>.35)Yaw=std::atan2(WY,WX)+Pi*.5;
  double Variation=0.;unsigned Valid=0;for(double DY:{-.25,.25})for(double DX:{-.25,.25}){const auto V=sample(X+DX,Y+DY);if(!Dry(V))continue;Variation=std::max(Variation,std::abs(V.HeightM-(Q.HeightM-(Q.NX*DX+Q.NY*DY)/Q.NZ)));++Valid;}
  const double Flat=Valid==4?1./(1.+Variation/.015):0.;
  C.push_back({I,X,Y,Yaw+.75*(ShoreBandRandom(H^51)-.5),.55*Flat+.33*Patch+.12*(1.-Dist/6.)});
 }
 std::sort(C.begin(),C.end(),[](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank>B.Rank:A.Slot<B.Slot;});Out.Candidates=unsigned(C.size());
 struct PairRank{unsigned Candidate=0,FormIndex=0;ProbeResult P;double Rank=0.;};
 std::vector<PairRank> Ranked;Ranked.reserve(C.size()*Forms.size());
 for(unsigned I=0;I<C.size();++I){const auto& P=C[I];
  for(unsigned J=0;J<Forms.size();++J){const auto& F=Forms[J];const double Rad=F.Radius()+.12;
   if(P.X-Rad<16.*TX||P.X+Rad>16.*(TX+1)||P.Y-Rad<16.*TY||P.Y+Rad>16.*(TY+1))continue;
   const auto R=Probe(F,P.X,P.Y,P.Yaw,sample,Out.ProbeQueries);++Out.ProbePairs;
   const bool Positive=R.Good==28u&&R.Slack>=0.&&R.Visible*2>=R.Interior;Out.ProbePositive+=unsigned(Positive);
   // Prioritize physical support/visible interior, then coherent patch rank,
   // never case-specific source substitutions or forced occupancy.
   const double Score=(R.Good==28u?2.:0.)+(R.Slack>=0.?2.:0.)+2.*double(R.Visible)/16.+.6*P.Rank+.25*std::min(1.,F.Area/.30)+.25*std::clamp(R.Slack/.03,0.,1.);
   Ranked.push_back({I,J,R,Score});
  }
 }
 std::sort(Ranked.begin(),Ranked.end(),[&](const auto& A,const auto& B){return A.Rank!=B.Rank?A.Rank>B.Rank:C[A.Candidate].Slot!=C[B.Candidate].Slot?C[A.Candidate].Slot<C[B.Candidate].Slot:Forms[A.FormIndex].Id<Forms[B.FormIndex].Id;});
 for(const auto& Pick:Ranked){
  if(Out.Seats.size()>=TileCap||Out.Area>=3.||Out.Checks>=CheckCap||Out.Fits>=FitCap)break;
  const auto& P=C[Pick.Candidate];const auto& F=Forms[Pick.FormIndex];const double Rad=F.Radius()+.12;
  if(std::any_of(Out.Seats.begin(),Out.Seats.end(),[&](const auto& A){return std::hypot(A.X-P.X,A.Y-P.Y)<.24;}))continue;
  ++Out.Checks;if(!clear(P.X,P.Y,Rad))continue;
   const auto Local=[&](double X,double Y){return clear(X,Y,.04);};++Out.Fits;auto Fit=Seat(F,P.X,P.Y,P.Yaw,Mesh,sample,Local,false);if(!Fit.Valid)++Out.Rejects[unsigned(Fit.Reject)];
   if(!Fit.Valid&&Out.Fits<FitCap&&(Fit.Reject==ThinSheetReject::SupportInterval||Fit.Reject==ThinSheetReject::VisibleRelief)){++Out.Fits;Fit=Seat(F,P.X,P.Y,P.Yaw,Mesh,sample,Local,true);if(!Fit.Valid)++Out.Rejects[unsigned(Fit.Reject)];}
   if(!Fit.Valid)continue;
   const auto Projected=ProjectedFootprint(F,P.X,P.Y,Fit);if(!InsideTile(Projected,TX,TY))continue;
   if(std::any_of(Out.Seats.begin(),Out.Seats.end(),[&](const auto& A){return !Separated(Projected,A.Foot);}))continue;
   bool Safe=true;double Crest=0.;const unsigned NX=unsigned(std::ceil((F.MaxX-F.MinX)/.10)),NY=unsigned(std::ceil((F.MaxY-F.MinY)/.10));
   if(!NX||!NY)continue;
   for(unsigned V=0;V<=NY&&Safe;++V)for(unsigned U=0;U<=NX;++U){const double X=F.MinX+(F.MaxX-F.MinX)*U/NX,Y=F.MinY+(F.MaxY-F.MinY)*V/NY;
    const auto Q=sample(P.X+Fit.XAxis.X*X+Fit.YAxis.X*Y+Fit.Normal.X*F.MaxZ,P.Y+Fit.XAxis.Y*X+Fit.YAxis.Y*Y+Fit.Normal.Y*F.MaxZ);
    if(!Dry(Q)){Safe=false;break;}Crest=std::max(Crest,Fit.Z+Fit.XAxis.Z*X+Fit.YAxis.Z*Y+Fit.Normal.Z*F.MaxZ-Q.HeightM);
   }
   if(!Safe){++Out.RectangleDryRejected;continue;}if(Crest>.10){++Out.RectangleCrestRejected;continue;}
   const auto Id=ShoreBandMix(Key^ShoreBandMix(P.Slot+0x534544ull)^ShoreBandMix(F.Id));if(!Id)continue;
   Out.Seats.push_back({Id,F.Id,P.X,P.Y,P.Yaw,Rad,F.Area,Crest,Fit,Projected});Out.Area+=F.Area;
 }
 return Out;
}
}

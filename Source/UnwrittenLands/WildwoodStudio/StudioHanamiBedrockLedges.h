#pragma once
// Standalone geometry qualification for purchased native open rock shells.
// No runtime placement, collision, nav, terrain edit, or inferred closed volume.
#include "StudioBedrockTriangleSeat.h"
#include "StudioAdaptiveMesh.h"
#include <limits>
namespace WildwoodStudio::HanamiBedrockLedges {
namespace S=BedrockTriangleSeat;
inline double Dot(S::P A,S::P B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
inline S::P Unit(S::P A){const double N=std::sqrt(S::Len2(A));return N>1.e-12?S::Mul(A,1./N):S::P{};}
struct SourceFrame{
 S::P Origin,AX,AY,N;
 bool Valid()const{return S::Finite(Origin)&&S::Finite(AX)&&S::Finite(AY)&&S::Finite(N)&&std::abs(S::Len2(AX)-1.)<1.e-9&&std::abs(S::Len2(AY)-1.)<1.e-9&&std::abs(S::Len2(N)-1.)<1.e-9&&std::abs(Dot(AX,AY))<1.e-9&&S::Len2(S::Sub(S::Cross3(AX,AY),N))<1.e-16;}
 S::P Rotate(S::P V)const{const auto D=S::Sub(V,Origin);return S::Add(S::Add(S::Mul(AX,D.X),S::Mul(AY,D.Y)),S::Mul(N,D.Z));}
 S::P World(S::P V,double X,double Y,double Z)const{return S::Add(Rotate(V),{X,Y,Z});}
};
struct SourceBounds{S::P Low{1.e9,1.e9,1.e9},High{-1.e9,-1.e9,-1.e9};};
inline SourceBounds Bounds(const S::Indexed& M){SourceBounds B;for(auto V:M.Points){B.Low={std::min(B.Low.X,V.X),std::min(B.Low.Y,V.Y),std::min(B.Low.Z,V.Z)};B.High={std::max(B.High.X,V.X),std::max(B.High.Y,V.Y),std::max(B.High.Z,V.Z)};}return B;}
inline bool Habitat(const AdaptiveQuery& Q){
 if(!Q.Valid||Q.Wet||Q.Channel||Q.DepthM>.001||Q.DrainageM<3.||Q.Rock<.58||Q.Exposure<.28||Q.NZ<.70||!std::isfinite(Q.NX+Q.NY+Q.NZ+Q.HeightM+Q.Rock+Q.Exposure+Q.DrainageM))return false;
 const double Grade=std::hypot(Q.NX,Q.NY)/Q.NZ;return Grade>=.42&&Grade<=.98;
}
// Align long native dimension with actual local contour, then rotate
// rigidly into the actual slope. No stretching, no vertex reauthoring.
inline SourceFrame Frame(const S::Indexed& M,const AdaptiveQuery& Q,bool Reverse){
 const auto B=Bounds(M);SourceFrame F;F.Origin=S::Mul(S::Add(B.Low,B.High),.5);
 if(!Habitat(Q)||M.Points.empty())return F;
 F.N=Unit({Q.NX,Q.NY,Q.NZ});auto Contour=Unit({-F.N.Y,F.N.X,0.});if(Reverse)Contour=S::Mul(Contour,-1.);
 if(B.High.X-B.Low.X>=B.High.Y-B.Low.Y){F.AX=Contour;F.AY=Unit(S::Cross3(F.N,F.AX));}
 else{F.AY=Contour;F.AX=Unit(S::Cross3(F.AY,F.N));}return F;
}
// Immutable final mesh facet lookup. Start excludes actual appended micro
// triangles, so make one index from ALL final index triples exactly once.
class Facets{
 const AdaptiveMesh* Mesh=nullptr;int Width=0;double Extent=0.;std::vector<std::vector<std::size_t>> Cells;
public:
 std::size_t FaceCount=0;
 bool Build(const AdaptiveMesh& M){
  Mesh=nullptr;FaceCount=0;Width=M.Cells();Extent=M.HalfExtent();Cells.clear();
  if(Width<=0||Width>1024||std::abs(Extent*2.-Width)>1.e-9||M.Indices().size()%3u||M.Indices().empty())return false;
  Cells.resize(std::size_t(Width)*std::size_t(Width));const auto& Ind=M.Indices();const auto& Vert=M.Vertices();
  for(std::size_t I=0;I<Ind.size();I+=3){
   if(Ind[I]>=Vert.size()||Ind[I+1]>=Vert.size()||Ind[I+2]>=Vert.size())return false;
   const auto& A=Vert[Ind[I]];const auto& B=Vert[Ind[I+1]];const auto& C=Vert[Ind[I+2]];
   const int X=int(std::floor((M.X(A)+M.X(B)+M.X(C))/3.+Extent)),Y=int(std::floor((M.Y(A)+M.Y(B)+M.Y(C))/3.+Extent));
   if(X<0||Y<0||X>=Width||Y>=Width)return false;
   for(const auto* V:{&A,&B,&C})if(M.X(*V)+Extent<X-1.e-9||M.X(*V)+Extent>X+1.+1.e-9||M.Y(*V)+Extent<Y-1.e-9||M.Y(*V)+Extent>Y+1.+1.e-9)return false;
   Cells[std::size_t(Y)*std::size_t(Width)+std::size_t(X)].push_back(I);++FaceCount;
  }
  if(FaceCount!=Ind.size()/3||std::any_of(Cells.begin(),Cells.end(),[](const auto& C){return C.empty();}))return false;Mesh=&M;return true;
 }
 template<class Fn> bool Visit(const S::Box& B,const Fn& fn)const{
  if(!Mesh||FaceCount!=Mesh->Indices().size()/3||B.X0< -Extent||B.Y0< -Extent||B.X1>=Extent||B.Y1>=Extent||B.X0>B.X1||B.Y0>B.Y1)return false;
  const int X0=std::max(0,int(std::floor(B.X0+Extent))-1),Y0=std::max(0,int(std::floor(B.Y0+Extent))-1),X1=int(std::floor(B.X1+Extent)),Y1=int(std::floor(B.Y1+Extent));
  const auto& I=Mesh->Indices();const auto& V=Mesh->Vertices();
  for(int Y=Y0;Y<=Y1;++Y)for(int X=X0;X<=X1;++X)for(auto K:Cells[std::size_t(Y)*std::size_t(Width)+std::size_t(X)]){
   S::Facet F;for(unsigned J=0;J<3;++J){const auto& P=V[I[K+J]];F[J]={{Mesh->X(P),Mesh->Y(P),P.HeightM},P.WaterM,P.DrainageM,P.Channel};}
   if(!fn(F))return false;
  }return true;
 }
};
struct Proposal{bool Valid=false;unsigned Form=0;std::uint64_t Id=0;double X=0.,Y=0.;SourceFrame Transform;S::Fit Contact;S::Box Footprint;};
inline std::uint64_t Mix(std::uint64_t X){X^=X>>30;X*=0xbf58476d1ce4e5b9ull;X^=X>>27;X*=0x94d049bb133111ebull;return X^(X>>31);}
inline bool Separate(const S::Box& A,const S::Box& B){constexpr double Margin=.5;return A.X1+Margin<=B.X0||B.X1+Margin<=A.X0||A.Y1+Margin<=B.Y0||B.Y1+Margin<=A.Y0;}
// Clear must conservatively confirm the COMPLETE projected footprint plus
// margin against existing roots/solid props/protected route, not sample center.
template<class Sample,class Visit,class Clear> Proposal Fit(const S::Indexed& Source,const S::Rim& Rim,unsigned Form,std::uint64_t Id,double X,double Y,bool Reverse,const Sample& sample,const Visit& visit,const Clear& clear){
 Proposal P;P.Form=Form;P.Id=Id;P.X=X;P.Y=Y;
 if(!Form||!Id||!Rim.Valid||Source.Points.empty()||Source.Triangles.empty()||Source.Triangles.size()>30000||!std::isfinite(X+Y))return P;
 const auto Center=sample(X,Y);if(!Habitat(Center))return P;
 P.Transform=Frame(Source,Center,Reverse);if(!P.Transform.Valid())return P;
 // Coherent rock shoulder, not isolated boulder on the grass boundary.
 for(auto O:{-1.5,1.5})for(auto Axis:{P.Transform.AX,P.Transform.AY}){
  const auto Q=sample(X+O*Axis.X,Y+O*Axis.Y);if(!Habitat(Q)||Dot(Unit({Q.NX,Q.NY,Q.NZ}),P.Transform.N)<.94)return P;
 }
 S::Indexed Rotated;Rotated.Triangles=Source.Triangles;Rotated.Points.reserve(Source.Points.size());
 for(auto V:Source.Points)Rotated.Points.push_back(P.Transform.Rotate(V));
 const auto B=Bounds(Rotated);P.Footprint={X+B.Low.X,Y+B.Low.Y,X+B.High.X,Y+B.High.Y};
 if(!clear(P.Footprint))return P;
 P.Contact=S::Seat(Rotated,Rim,{X,Y,0.},visit);P.Valid=P.Contact.Valid;
 return P;
}
struct Model{unsigned Id=0;S::Indexed Geometry;S::Rim Rim;};
struct Plan{unsigned Candidates=0,Attempts=0,Accepted=0,Triangles=0;double ProjectedVisibleM2=0.;std::vector<Proposal> Seats;};
inline constexpr unsigned FitCap=12,SeatCap=2,TriangleCap=36000;
// Signed 16m tile, irregular coherent contour cells. Large authentic ledges
// are deliberately rare. All footprints remain inside tile with .5m reserve,
// maintaining cross-tile spacing independently without seam-dependent cull.
template<class Sample,class Visit,class Clear> Plan Build(std::uint64_t Seed,int TX,int TY,const std::vector<Model>& Models,const Sample& sample,const Visit& visit,const Clear& clear){
 Plan Out;if(Models.empty()||Models.size()>4)return Out;
 struct Candidate{double X,Y,Score;std::uint64_t Id;};std::vector<Candidate> C;
 auto UnitHash=[](std::uint64_t K){return double(K>>11)*(1./9007199254740992.);};
 for(int J=0;J<4;++J)for(int I=0;I<4;++I){
  const auto K=Mix(Seed^Mix(std::uint64_t(std::int64_t(TX*4+I)))^Mix(std::uint64_t(std::int64_t(TY*4+J))+0x9e3779b97f4a7c15ull));
  if(!K)continue;const double X=16.*TX+4.*(I+.5)+1.4*(UnitHash(Mix(K^1ull))-.5),Y=16.*TY+4.*(J+.5)+1.4*(UnitHash(Mix(K^2ull))-.5);
  const auto Q=sample(X,Y);if(!Habitat(Q))continue;++Out.Candidates;
  C.push_back({X,Y,Q.Rock*.55+Q.Exposure*.25+std::hypot(Q.NX,Q.NY)/Q.NZ*.20+.04*UnitHash(K),K});
 }
 std::sort(C.begin(),C.end(),[](const auto& A,const auto& B){return A.Score!=B.Score?A.Score>B.Score:A.Id<B.Id;});
 for(const auto& Hit:C){
  if(Out.Attempts>=FitCap||Out.Seats.size()>=SeatCap)break;
  for(std::size_t I=0;I<Models.size()&&Out.Attempts<FitCap;++I){
   const auto& M=Models[(I+std::size_t(Hit.Id%Models.size()))%Models.size()];
   if(!M.Id||M.Geometry.Triangles.size()>TriangleCap-Out.Triangles)continue;
   const auto Cl=[&](const S::Box& F){if(F.X0<16.*TX+.5||F.X1>16.*(TX+1)-.5||F.Y0<16.*TY+.5||F.Y1>16.*(TY+1)-.5||!clear(F))return false;for(const auto& P:Out.Seats)if(!Separate(F,P.Footprint))return false;return true;};
   ++Out.Attempts;auto P=Fit(M.Geometry,M.Rim,M.Id,Mix(Hit.Id^M.Id),Hit.X,Hit.Y,(Hit.Id&1u)!=0,sample,visit,Cl);
   if(!P.Valid)continue;Out.Triangles+=unsigned(M.Geometry.Triangles.size());Out.ProjectedVisibleM2+=P.Contact.VisibleSurfaceM2;Out.Seats.push_back(P);++Out.Accepted;break;
  }
 }return Out;
}
inline bool RuntimeAdmit(const S::NativeGate& G,bool CompleteClear,bool ExactCurrentGeometry,bool SourceReceipt){
 return G.Valid()&&CompleteClear&&ExactCurrentGeometry&&SourceReceipt;
}
}
